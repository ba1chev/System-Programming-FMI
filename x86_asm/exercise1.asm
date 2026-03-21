section .text
    global _start

_start:
    xor rax, rax
    xor rbx, rbx

    add rax, 5
    add rbx, 7
    add rax, rbx

    mov rdi, rax
    mov rax, 60
    syscall
