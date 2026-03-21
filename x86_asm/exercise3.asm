section .data
    string1 db "Yoan", 10
    len1 equ $ - string1

    string2 db "Desislavov", 10
    len2 equ $ - string2

    string3 db "Baychev", 10
    len3 equ $ - string3

section .text
    global _start

_start:
    mov rax, 1
    mov rdi, 1
    mov rsi, string1
    mov rdx, len1
    syscall

    mov rax, 1
    mov rdi, 1
    mov rsi, string2
    mov rdx, len2
    syscall

    mov rax, 1
    mov rdi, 1
    mov rsi, string3
    mov rdx, len3
    syscall

    mov rax, 60
    xor rdi, rdi
    syscall
