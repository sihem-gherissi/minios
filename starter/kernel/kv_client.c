#include "kv_client.h"
#include "net.h"
#include "socket.h"
#include "interrupts.h"
#include "serial.h"
#include <stddef.h>
#include <stdint.h>

static int kv_parse_ip(const char *s, uint32_t *out) {
    uint32_t parts[4] = {0, 0, 0, 0};
    unsigned idx = 0, digits = 0;
    if (!s || !*s) return -1;
    while (*s) {
        if (*s >= '0' && *s <= '9') {
            parts[idx] = parts[idx] * 10u + (uint32_t)(*s - '0');
            if (parts[idx] > 255u || ++digits > 3u) return -1;
        } else if (*s == '.') {
            if (!digits || idx == 3u) return -1;
            idx++;
            digits = 0;
        } else {
            return -1;
        }
        s++;
    }
    if (idx != 3u || !digits) return -1;
    *out = (parts[0] << 24) | (parts[1] << 16) | (parts[2] << 8) | parts[3];
    return 0;
}

static int kv_parse_port(const char *s, uint32_t *out) {
    uint32_t v = 0;
    unsigned digits = 0;
    if (!s || !*s) return -1;
    while (*s) {
        if (*s < '0' || *s > '9') return -1;
        v = v * 10u + (uint32_t)(*s - '0');
        if (v > 65535u || ++digits > 5u) return -1;
        s++;
    }
    if (!v) return -1;
    *out = v;
    return 0;
}

static unsigned kv_len(const char *s) {
    unsigned n = 0;
    while (s[n]) n++;
    return n;
}

int kv_command(const char *ip, const char *port_str, const char *cmd) {
    uint32_t addr = 0, port = 0;
    if (net_ready() != 0) {
        (void)serial_write("kv: network offline (run dhcp first)\n");
        return -107;
    }
    if (kv_parse_ip(ip, &addr) || kv_parse_port(port_str, &port) || !cmd || !*cmd) {
        (void)serial_write("Usage: kv <ip> <port> <command>\n");
        return -22;
    }
    int fd = socket_open(0, SOCK_TCP);
    if (fd < 0) {
        (void)serial_write("kv: socket_open failed\n");
        return fd;
    }
    int rc = socket_connect(0, (unsigned)fd, addr, port);
    if (rc < 0) {
        (void)socket_close(0, (unsigned)fd);
        (void)serial_write("kv: connect failed\n");
        return rc;
    }
    uint64_t start = timer_now();
    int connected = 0;
    while (timer_now() - start < 500u) {
        net_poll();
        socket_service();
        int st = socket_status(0, (unsigned)fd);
        if (st < 0) break;
        if ((unsigned)st & SOCK_CONNECTED) { connected = 1; break; }
        __asm__ volatile ("pause");
    }
    if (!connected) {
        (void)socket_close(0, (unsigned)fd);
        (void)serial_write("kv: connect timeout\n");
        return -110;
    }
    uint8_t tx[256];
    unsigned n = kv_len(cmd);
    if (n + 1u >= sizeof(tx)) {
        (void)socket_close(0, (unsigned)fd);
        (void)serial_write("kv: command too long\n");
        return -22;
    }
    for (unsigned i = 0; i < n; i++) tx[i] = (uint8_t)cmd[i];
    tx[n++] = (uint8_t)'\n';
    rc = socket_send(0, (unsigned)fd, tx, n);
    if (rc < 0) {
        (void)socket_close(0, (unsigned)fd);
        (void)serial_write("kv: send failed\n");
        return rc;
    }
    uint8_t rx[512];
    int got = 0;
    start = timer_now();
    while (timer_now() - start < 300u) {
        net_poll();
        socket_service();
        int st = socket_status(0, (unsigned)fd);
        if (st < 0) break;
        if ((unsigned)st & SOCK_READABLE) {
            int r = socket_recv(0, (unsigned)fd, rx, sizeof(rx) - 1u);
            if (r > 0) {
                rx[r] = 0;
                (void)serial_write((const char *)rx);
                if (rx[r - 1] != '\n') (void)serial_write("\n");
                got = 1;
                break;
            }
        }
        if ((unsigned)st & SOCK_EOF) break;
        __asm__ volatile ("pause");
    }
    (void)socket_close(0, (unsigned)fd);
    if (!got) {
        (void)serial_write("kv: no response\n");
        return -110;
    }
    return 0;
}
