BITS 64
section .rodata
global big_elf, big_elf_end
big_elf:
incbin "build/big.embed.elf"
big_elf_end:
section .note.GNU-stack noalloc noexec nowrite progbits
