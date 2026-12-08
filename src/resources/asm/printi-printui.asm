; Printi and Printui routines for assembler
; Written by Rylan Reeves, 11-29-26

;list of registers modified by printi/printui:
;rax,rbx,rcx,rdx,rdi,rsi,rsp,r8
;takes rax as an argument, prints whatever is in that area as an integer.

printi:
    cmp rax, 0
    jge printui ;treat positive signed integers as unsigned integers

    mov rbx, rax
    mov rax, 0
    sub rax, rbx
    mov r8, rax ;save rax in r8 as positive integer

    push qword '-'

    mov rax, 1  ;make the integer positive and print a negative sign
    mov rdi, 1
    mov rsi, rsp
    mov rdx, 1
    syscall

    add rsp, 8  ;clean up the stack

    mov rax, r8 ;make sure the two agree

printui:
    mov r8, rax ;save rax in r8, for unsigned integers
    xor rcx, rcx;turn rcx to 0.

loop_enter:

    mov rbx, 10 ;our divisor
    mov rax, r8 ;our dividend

    xor rdx, rdx

    div rbx     ;quotient on rax and remainder on rdx

    mov r8, rax ;save it for later

    add rdx, '0'
    push rdx    ;push it as a qword

    inc rcx     ;increment the stack pointer

    cmp r8, 0
    jnz loop_enter   ;if there's still more number left, go to the next loop segment

print_enter:

    mov rax, 1  ;print out the current integer
    mov rdi, 1
    mov rsi, rsp
    mov rdx, 1
    syscall

    dec rcx     ; decrement the loop counter
    add rsp, 8

    cmp rcx, 0  ;if there's still more number left, keep printing
    jnz print_enter

    push qword 0xa ;newline

    mov rax, 1  ;print newline
    mov rdi, 1
    mov rsi, rsp
    mov rdx, 1
    syscall

    pop rax

    ret ;return when finished
