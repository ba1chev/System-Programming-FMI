section .data
    exampleText db "Hello world!", 10
    lenOfExampleText dq 12

section .text
    global _start

_start:
    mov rax, 1
    mov rdi, 1
    mov rsi, exampleText
    mov rdx, lenOfExampleText
    syscall

    mov rax, 60
    xor rdi, rdi
    syscall
