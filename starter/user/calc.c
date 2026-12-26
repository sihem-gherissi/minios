/* Interactive integer calculator: "a op b" with + - * /, q to quit. */
#include "mini.h"
/* Parse an optionally negative integer of at most 9 digits. */
static const char *number(const char *p, int64_t *out) {
    while (*p == ' ') p++;
    int negative = *p == '-'; if (negative) p++;
    int64_t value = 0; unsigned digits = 0;
    while (*p >= '0' && *p <= '9' && digits < 9) { value = value * 10 + (*p++ - '0'); digits++; }
    if (!digits || (*p >= '0' && *p <= '9')) return NULL;
    *out = negative ? -value : value;
    return p;
}
int user_main(uint64_t root) {
    mini_init(root);
    if (print("calc: type a op b (+ - * /), or q to quit\n")) return 1;
    for (;;) {
        char line[64];
        if (print("calc> ") || read_line(line, sizeof(line)) < 0) return 2;
        if (line[0] == 'q' && !line[1]) return 0;
        int64_t a, b; char op = 0;
        const char *p = number(line, &a);
        if (p) { while (*p == ' ') p++; op = *p; if (op) p = number(p + 1, &b); }
        while (p && *p == ' ') p++;
        if (!p || *p || (op != '+' && op != '-' && op != '*' && op != '/')) (void)print("error: expected a op b\n");
        else if (op == '/' && !b) (void)print("error: division by zero\n");
        else {
            (void)print_number(op == '+' ? a + b : op == '-' ? a - b : op == '*' ? a * b : a / b);
            (void)print("\n");
        }
    }
}
