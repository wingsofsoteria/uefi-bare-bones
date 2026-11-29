[bits 64]

global setup_dl_resolver
extern dl_resolver

section .text

setup_dl_resolver: 
	pop rdi
	pop rsi
	call dl_resolver
	ret
