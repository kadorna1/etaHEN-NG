.intel_syntax noprefix
.text

.section .text.prologue
.global hen_kernel_entry
hen_kernel_entry:
    jmp		kernel_main
