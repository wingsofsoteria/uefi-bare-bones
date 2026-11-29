[bits 64]
extern kmain
global _start
global _halt
global call_function
global call_command
section .text

_start:
xor rbp, rbp
call kmain
jmp _halt

_halt:
hlt
jmp _halt


call_command:
	mov rdi, rax
	mov rsi, rdi
	jmp rax
call_function:
	jmp rdi
