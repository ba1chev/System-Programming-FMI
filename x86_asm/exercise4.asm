section .data
    array db 1,2,3,4,5,6,7,8,9,10
    sizeOfArray equ $ - array

section .bss
    buffer resb 16

section .text
    global _start

_start:
    xor rbx, rbx            
    xor rcx, rcx            

loop:
    mov al, [array + rbx]
    add cl, al
    inc rbx
    cmp rbx, sizeOfArray
    jne loop

printSum:
    mov rax, rcx            
    lea rsi, [buffer + 15]  
    mov byte [rsi], 10      
    mov r8, 1               

convert:
    dec rsi
    xor rdx, rdx
    mov rbx, 10
    div rbx                 
    add dl, '0'             
    mov [rsi], dl
    inc r8
    test rax, rax
    jnz convert

    mov rax, 1              
    mov rdi, 1              
    mov rdx, r8             
    syscall

end:
    mov rax, 60             
    xor rdi, rdi
    syscall
