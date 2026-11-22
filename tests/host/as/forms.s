	.text
back:
	nop
#---
	mov %bl, %bl
	mov %bl, %al
	mov %bl, %cl
	mov %bl, 12(%ebx,%esi,4)
	mov %bl, sym
	mov %al, %bl
	mov %al, %al
	mov %al, %cl
	mov %al, 12(%ebx,%esi,4)
	mov %al, sym
	mov %cl, %bl
	mov %cl, %al
	mov %cl, %cl
	mov %cl, 12(%ebx,%esi,4)
	mov %cl, sym
	mov %bx, %bx
	mov %bx, %ax
	mov %bx, %dx
	mov %bx, 12(%ebx,%esi,4)
	mov %bx, sym
	mov %ax, %bx
	mov %ax, %ax
	mov %ax, %dx
	mov %ax, 12(%ebx,%esi,4)
	mov %ax, sym
	mov %dx, %bx
	mov %dx, %ax
	mov %dx, %dx
	mov %dx, 12(%ebx,%esi,4)
	mov %dx, sym
	mov %ebx, %ebx
	mov %ebx, %eax
	mov %ebx, 12(%ebx,%esi,4)
	mov %ebx, sym
	mov %eax, %ebx
	mov %eax, %eax
	mov %eax, 12(%ebx,%esi,4)
	mov %eax, sym
	mov $1, %bl
	mov $1, %al
	mov $1, %cl
	mov $1, %bx
	mov $1, %ax
	mov $1, %dx
	mov $1, %ebx
	mov $1, %eax
	mov $3, %bl
	mov $3, %al
	mov $3, %cl
	mov $3, %bx
	mov $3, %ax
	mov $3, %dx
	mov $3, %ebx
	mov $3, %eax
	mov $100, %bl
	mov $100, %al
	mov $100, %cl
	mov $100, %bx
	mov $100, %ax
	mov $100, %dx
	mov $100, %ebx
	mov $100, %eax
	mov $-100, %bl
	mov $-100, %al
	mov $-100, %cl
	mov $-100, %bx
	mov $-100, %ax
	mov $-100, %dx
	mov $-100, %ebx
	mov $-100, %eax
	mov $1000, %bx
	mov $1000, %ax
	mov $1000, %dx
	mov $1000, %ebx
	mov $1000, %eax
	mov $100000, %ebx
	mov $100000, %eax
	mov $sym, %ebx
	mov $sym, %eax
	mov 12(%ebx,%esi,4), %bl
	mov 12(%ebx,%esi,4), %al
	mov 12(%ebx,%esi,4), %cl
	mov 12(%ebx,%esi,4), %bx
	mov 12(%ebx,%esi,4), %ax
	mov 12(%ebx,%esi,4), %dx
	mov 12(%ebx,%esi,4), %ebx
	mov 12(%ebx,%esi,4), %eax
	mov sym, %bl
	mov sym, %al
	mov sym, %cl
	mov sym, %bx
	mov sym, %ax
	mov sym, %dx
	mov sym, %ebx
	mov sym, %eax
	movb %bl, %bl
	movb %bl, %al
	movb %bl, %cl
	movb %bl, 12(%ebx,%esi,4)
	movb %bl, sym
	movb %al, %bl
	movb %al, %al
	movb %al, %cl
	movb %al, 12(%ebx,%esi,4)
	movb %al, sym
	movb %cl, %bl
	movb %cl, %al
	movb %cl, %cl
	movb %cl, 12(%ebx,%esi,4)
	movb %cl, sym
	movb $1, %bl
	movb $1, %al
	movb $1, %cl
	movb $1, 12(%ebx,%esi,4)
	movb $1, sym
	movb $3, %bl
	movb $3, %al
	movb $3, %cl
	movb $3, 12(%ebx,%esi,4)
	movb $3, sym
	movb $100, %bl
	movb $100, %al
	movb $100, %cl
	movb $100, 12(%ebx,%esi,4)
	movb $100, sym
	movb $-100, %bl
	movb $-100, %al
	movb $-100, %cl
	movb $-100, 12(%ebx,%esi,4)
	movb $-100, sym
	movb 12(%ebx,%esi,4), %bl
	movb 12(%ebx,%esi,4), %al
	movb 12(%ebx,%esi,4), %cl
	movb sym, %bl
	movb sym, %al
	movb sym, %cl
	movw %bx, %bx
	movw %bx, %ax
	movw %bx, %dx
	movw %bx, 12(%ebx,%esi,4)
	movw %bx, sym
	movw %ax, %bx
	movw %ax, %ax
	movw %ax, %dx
	movw %ax, 12(%ebx,%esi,4)
	movw %ax, sym
	movw %dx, %bx
	movw %dx, %ax
	movw %dx, %dx
	movw %dx, 12(%ebx,%esi,4)
	movw %dx, sym
	movw $1, %bx
	movw $1, %ax
	movw $1, %dx
	movw $1, 12(%ebx,%esi,4)
	movw $1, sym
	movw $3, %bx
	movw $3, %ax
	movw $3, %dx
	movw $3, 12(%ebx,%esi,4)
	movw $3, sym
	movw $100, %bx
	movw $100, %ax
	movw $100, %dx
	movw $100, 12(%ebx,%esi,4)
	movw $100, sym
	movw $-100, %bx
	movw $-100, %ax
	movw $-100, %dx
	movw $-100, 12(%ebx,%esi,4)
	movw $-100, sym
	movw $1000, %bx
	movw $1000, %ax
	movw $1000, %dx
	movw $1000, 12(%ebx,%esi,4)
	movw $1000, sym
	movw 12(%ebx,%esi,4), %bx
	movw 12(%ebx,%esi,4), %ax
	movw 12(%ebx,%esi,4), %dx
	movw sym, %bx
	movw sym, %ax
	movw sym, %dx
	movl %ebx, %ebx
	movl %ebx, %eax
	movl %ebx, 12(%ebx,%esi,4)
	movl %ebx, sym
	movl %eax, %ebx
	movl %eax, %eax
	movl %eax, 12(%ebx,%esi,4)
	movl %eax, sym
	movl $1, %ebx
	movl $1, %eax
	movl $1, 12(%ebx,%esi,4)
	movl $1, sym
	movl $3, %ebx
	movl $3, %eax
	movl $3, 12(%ebx,%esi,4)
	movl $3, sym
	movl $100, %ebx
	movl $100, %eax
	movl $100, 12(%ebx,%esi,4)
	movl $100, sym
	movl $-100, %ebx
	movl $-100, %eax
	movl $-100, 12(%ebx,%esi,4)
	movl $-100, sym
	movl $1000, %ebx
	movl $1000, %eax
	movl $1000, 12(%ebx,%esi,4)
	movl $1000, sym
	movl $100000, %ebx
	movl $100000, %eax
	movl $100000, 12(%ebx,%esi,4)
	movl $100000, sym
	movl $sym, %ebx
	movl $sym, %eax
	movl $sym, 12(%ebx,%esi,4)
	movl $sym, sym
	movl 12(%ebx,%esi,4), %ebx
	movl 12(%ebx,%esi,4), %eax
	movl sym, %ebx
	movl sym, %eax
	movzb %bl, %bx
	movzb %bl, %ax
	movzb %bl, %dx
	movzb %bl, %ebx
	movzb %bl, %eax
	movzb %al, %bx
	movzb %al, %ax
	movzb %al, %dx
	movzb %al, %ebx
	movzb %al, %eax
	movzb %cl, %bx
	movzb %cl, %ax
	movzb %cl, %dx
	movzb %cl, %ebx
	movzb %cl, %eax
	movzb 12(%ebx,%esi,4), %bx
	movzb 12(%ebx,%esi,4), %ax
	movzb 12(%ebx,%esi,4), %dx
	movzb 12(%ebx,%esi,4), %ebx
	movzb 12(%ebx,%esi,4), %eax
	movzb sym, %bx
	movzb sym, %ax
	movzb sym, %dx
	movzb sym, %ebx
	movzb sym, %eax
	movzbw %bl, %bx
	movzbw %bl, %ax
	movzbw %bl, %dx
	movzbw %al, %bx
	movzbw %al, %ax
	movzbw %al, %dx
	movzbw %cl, %bx
	movzbw %cl, %ax
	movzbw %cl, %dx
	movzbw 12(%ebx,%esi,4), %bx
	movzbw 12(%ebx,%esi,4), %ax
	movzbw 12(%ebx,%esi,4), %dx
	movzbw sym, %bx
	movzbw sym, %ax
	movzbw sym, %dx
	movzbl %bl, %ebx
	movzbl %bl, %eax
	movzbl %al, %ebx
	movzbl %al, %eax
	movzbl %cl, %ebx
	movzbl %cl, %eax
	movzbl 12(%ebx,%esi,4), %ebx
	movzbl 12(%ebx,%esi,4), %eax
	movzbl sym, %ebx
	movzbl sym, %eax
	movzw %bx, %ebx
	movzw %bx, %eax
	movzw %ax, %ebx
	movzw %ax, %eax
	movzw %dx, %ebx
	movzw %dx, %eax
	movzw 12(%ebx,%esi,4), %ebx
	movzw 12(%ebx,%esi,4), %eax
	movzw sym, %ebx
	movzw sym, %eax
	movzwl %bx, %ebx
	movzwl %bx, %eax
	movzwl %ax, %ebx
	movzwl %ax, %eax
	movzwl %dx, %ebx
	movzwl %dx, %eax
	movzwl 12(%ebx,%esi,4), %ebx
	movzwl 12(%ebx,%esi,4), %eax
	movzwl sym, %ebx
	movzwl sym, %eax
	movsb
	movsb %bl, %bx
	movsb %bl, %ax
	movsb %bl, %dx
	movsb %bl, %ebx
	movsb %bl, %eax
	movsb %al, %bx
	movsb %al, %ax
	movsb %al, %dx
	movsb %al, %ebx
	movsb %al, %eax
	movsb %cl, %bx
	movsb %cl, %ax
	movsb %cl, %dx
	movsb %cl, %ebx
	movsb %cl, %eax
	movsb 12(%ebx,%esi,4), %bx
	movsb 12(%ebx,%esi,4), %ax
	movsb 12(%ebx,%esi,4), %dx
	movsb 12(%ebx,%esi,4), %ebx
	movsb 12(%ebx,%esi,4), %eax
	movsb sym, %bx
	movsb sym, %ax
	movsb sym, %dx
	movsb sym, %ebx
	movsb sym, %eax
	movsbw %bl, %bx
	movsbw %bl, %ax
	movsbw %bl, %dx
	movsbw %al, %bx
	movsbw %al, %ax
	movsbw %al, %dx
	movsbw %cl, %bx
	movsbw %cl, %ax
	movsbw %cl, %dx
	movsbw 12(%ebx,%esi,4), %bx
	movsbw 12(%ebx,%esi,4), %ax
	movsbw 12(%ebx,%esi,4), %dx
	movsbw sym, %bx
	movsbw sym, %ax
	movsbw sym, %dx
	movsbl %bl, %ebx
	movsbl %bl, %eax
	movsbl %al, %ebx
	movsbl %al, %eax
	movsbl %cl, %ebx
	movsbl %cl, %eax
	movsbl 12(%ebx,%esi,4), %ebx
	movsbl 12(%ebx,%esi,4), %eax
	movsbl sym, %ebx
	movsbl sym, %eax
	movsw
	movsw %bx, %ebx
	movsw %bx, %eax
	movsw %ax, %ebx
	movsw %ax, %eax
	movsw %dx, %ebx
	movsw %dx, %eax
	movsw 12(%ebx,%esi,4), %ebx
	movsw 12(%ebx,%esi,4), %eax
	movsw sym, %ebx
	movsw sym, %eax
	movswl %bx, %ebx
	movswl %bx, %eax
	movswl %ax, %ebx
	movswl %ax, %eax
	movswl %dx, %ebx
	movswl %dx, %eax
	movswl 12(%ebx,%esi,4), %ebx
	movswl 12(%ebx,%esi,4), %eax
	movswl sym, %ebx
	movswl sym, %eax
	lea 12(%ebx,%esi,4), %bx
	lea 12(%ebx,%esi,4), %ax
	lea 12(%ebx,%esi,4), %dx
	lea 12(%ebx,%esi,4), %ebx
	lea 12(%ebx,%esi,4), %eax
	lea sym, %bx
	lea sym, %ax
	lea sym, %dx
	lea sym, %ebx
	lea sym, %eax
	leaw 12(%ebx,%esi,4), %bx
	leaw 12(%ebx,%esi,4), %ax
	leaw 12(%ebx,%esi,4), %dx
	leaw sym, %bx
	leaw sym, %ax
	leaw sym, %dx
	leal 12(%ebx,%esi,4), %ebx
	leal 12(%ebx,%esi,4), %eax
	leal sym, %ebx
	leal sym, %eax
	xchg %bl, %bl
	xchg %bl, %al
	xchg %bl, %cl
	xchg %bl, 12(%ebx,%esi,4)
	xchg %bl, sym
	xchg %al, %bl
	xchg %al, %al
	xchg %al, %cl
	xchg %al, 12(%ebx,%esi,4)
	xchg %al, sym
	xchg %cl, %bl
	xchg %cl, %al
	xchg %cl, %cl
	xchg %cl, 12(%ebx,%esi,4)
	xchg %cl, sym
	xchg %bx, %bx
	xchg %bx, %ax
	xchg %bx, %dx
	xchg %bx, 12(%ebx,%esi,4)
	xchg %bx, sym
	xchg %ax, %bx
	xchg %ax, %ax
	xchg %ax, %dx
	xchg %ax, 12(%ebx,%esi,4)
	xchg %ax, sym
	xchg %dx, %bx
	xchg %dx, %ax
	xchg %dx, %dx
	xchg %dx, 12(%ebx,%esi,4)
	xchg %dx, sym
	xchg %ebx, %ebx
	xchg %ebx, %eax
	xchg %ebx, 12(%ebx,%esi,4)
	xchg %ebx, sym
	xchg %eax, %ebx
	xchg %eax, %eax
	xchg %eax, 12(%ebx,%esi,4)
	xchg %eax, sym
	xchg 12(%ebx,%esi,4), %bl
	xchg 12(%ebx,%esi,4), %al
	xchg 12(%ebx,%esi,4), %cl
	xchg 12(%ebx,%esi,4), %bx
	xchg 12(%ebx,%esi,4), %ax
	xchg 12(%ebx,%esi,4), %dx
	xchg 12(%ebx,%esi,4), %ebx
	xchg 12(%ebx,%esi,4), %eax
	xchg sym, %bl
	xchg sym, %al
	xchg sym, %cl
	xchg sym, %bx
	xchg sym, %ax
	xchg sym, %dx
	xchg sym, %ebx
	xchg sym, %eax
	xchgb %bl, %bl
	xchgb %bl, %al
	xchgb %bl, %cl
	xchgb %bl, 12(%ebx,%esi,4)
	xchgb %bl, sym
	xchgb %al, %bl
	xchgb %al, %al
	xchgb %al, %cl
	xchgb %al, 12(%ebx,%esi,4)
	xchgb %al, sym
	xchgb %cl, %bl
	xchgb %cl, %al
	xchgb %cl, %cl
	xchgb %cl, 12(%ebx,%esi,4)
	xchgb %cl, sym
	xchgb 12(%ebx,%esi,4), %bl
	xchgb 12(%ebx,%esi,4), %al
	xchgb 12(%ebx,%esi,4), %cl
	xchgb sym, %bl
	xchgb sym, %al
	xchgb sym, %cl
	xchgw %bx, %bx
	xchgw %bx, %ax
	xchgw %bx, %dx
	xchgw %bx, 12(%ebx,%esi,4)
	xchgw %bx, sym
	xchgw %ax, %bx
	xchgw %ax, %ax
	xchgw %ax, %dx
	xchgw %ax, 12(%ebx,%esi,4)
	xchgw %ax, sym
	xchgw %dx, %bx
	xchgw %dx, %ax
	xchgw %dx, %dx
	xchgw %dx, 12(%ebx,%esi,4)
	xchgw %dx, sym
	xchgw 12(%ebx,%esi,4), %bx
	xchgw 12(%ebx,%esi,4), %ax
	xchgw 12(%ebx,%esi,4), %dx
	xchgw sym, %bx
	xchgw sym, %ax
	xchgw sym, %dx
	xchgl %ebx, %ebx
	xchgl %ebx, %eax
	xchgl %ebx, 12(%ebx,%esi,4)
	xchgl %ebx, sym
	xchgl %eax, %ebx
	xchgl %eax, %eax
	xchgl %eax, 12(%ebx,%esi,4)
	xchgl %eax, sym
	xchgl 12(%ebx,%esi,4), %ebx
	xchgl 12(%ebx,%esi,4), %eax
	xchgl sym, %ebx
	xchgl sym, %eax
	add %bl, %bl
	add %bl, %al
	add %bl, %cl
	add %bl, 12(%ebx,%esi,4)
	add %bl, sym
	add %al, %bl
	add %al, %al
	add %al, %cl
	add %al, 12(%ebx,%esi,4)
	add %al, sym
	add %cl, %bl
	add %cl, %al
	add %cl, %cl
	add %cl, 12(%ebx,%esi,4)
	add %cl, sym
	add %bx, %bx
	add %bx, %ax
	add %bx, %dx
	add %bx, 12(%ebx,%esi,4)
	add %bx, sym
	add %ax, %bx
	add %ax, %ax
	add %ax, %dx
	add %ax, 12(%ebx,%esi,4)
	add %ax, sym
	add %dx, %bx
	add %dx, %ax
	add %dx, %dx
	add %dx, 12(%ebx,%esi,4)
	add %dx, sym
	add %ebx, %ebx
	add %ebx, %eax
	add %ebx, 12(%ebx,%esi,4)
	add %ebx, sym
	add %eax, %ebx
	add %eax, %eax
	add %eax, 12(%ebx,%esi,4)
	add %eax, sym
	add $1, %bl
	add $1, %al
	add $1, %cl
	add $1, %bx
	add $1, %ax
	add $1, %dx
	add $1, %ebx
	add $1, %eax
	add $3, %bl
	add $3, %al
	add $3, %cl
	add $3, %bx
	add $3, %ax
	add $3, %dx
	add $3, %ebx
	add $3, %eax
	add $100, %bl
	add $100, %al
	add $100, %cl
	add $100, %bx
	add $100, %ax
	add $100, %dx
	add $100, %ebx
	add $100, %eax
	add $-100, %bl
	add $-100, %al
	add $-100, %cl
	add $-100, %bx
	add $-100, %ax
	add $-100, %dx
	add $-100, %ebx
	add $-100, %eax
	add $1000, %bx
	add $1000, %ax
	add $1000, %dx
	add $1000, %ebx
	add $1000, %eax
	add $100000, %ebx
	add $100000, %eax
	add $sym, %ebx
	add $sym, %eax
	add 12(%ebx,%esi,4), %bl
	add 12(%ebx,%esi,4), %al
	add 12(%ebx,%esi,4), %cl
	add 12(%ebx,%esi,4), %bx
	add 12(%ebx,%esi,4), %ax
	add 12(%ebx,%esi,4), %dx
	add 12(%ebx,%esi,4), %ebx
	add 12(%ebx,%esi,4), %eax
	add sym, %bl
	add sym, %al
	add sym, %cl
	add sym, %bx
	add sym, %ax
	add sym, %dx
	add sym, %ebx
	add sym, %eax
	addb %bl, %bl
	addb %bl, %al
	addb %bl, %cl
	addb %bl, 12(%ebx,%esi,4)
	addb %bl, sym
	addb %al, %bl
	addb %al, %al
	addb %al, %cl
	addb %al, 12(%ebx,%esi,4)
	addb %al, sym
	addb %cl, %bl
	addb %cl, %al
	addb %cl, %cl
	addb %cl, 12(%ebx,%esi,4)
	addb %cl, sym
	addb $1, %bl
	addb $1, %al
	addb $1, %cl
	addb $1, 12(%ebx,%esi,4)
	addb $1, sym
	addb $3, %bl
	addb $3, %al
	addb $3, %cl
	addb $3, 12(%ebx,%esi,4)
	addb $3, sym
	addb $100, %bl
	addb $100, %al
	addb $100, %cl
	addb $100, 12(%ebx,%esi,4)
	addb $100, sym
	addb $-100, %bl
	addb $-100, %al
	addb $-100, %cl
	addb $-100, 12(%ebx,%esi,4)
	addb $-100, sym
	addb 12(%ebx,%esi,4), %bl
	addb 12(%ebx,%esi,4), %al
	addb 12(%ebx,%esi,4), %cl
	addb sym, %bl
	addb sym, %al
	addb sym, %cl
	addw %bx, %bx
	addw %bx, %ax
	addw %bx, %dx
	addw %bx, 12(%ebx,%esi,4)
	addw %bx, sym
	addw %ax, %bx
	addw %ax, %ax
	addw %ax, %dx
	addw %ax, 12(%ebx,%esi,4)
	addw %ax, sym
	addw %dx, %bx
	addw %dx, %ax
	addw %dx, %dx
	addw %dx, 12(%ebx,%esi,4)
	addw %dx, sym
	addw $1, %bx
	addw $1, %ax
	addw $1, %dx
	addw $1, 12(%ebx,%esi,4)
	addw $1, sym
	addw $3, %bx
	addw $3, %ax
	addw $3, %dx
	addw $3, 12(%ebx,%esi,4)
	addw $3, sym
	addw $100, %bx
	addw $100, %ax
	addw $100, %dx
	addw $100, 12(%ebx,%esi,4)
	addw $100, sym
	addw $-100, %bx
	addw $-100, %ax
	addw $-100, %dx
	addw $-100, 12(%ebx,%esi,4)
	addw $-100, sym
	addw $1000, %bx
	addw $1000, %ax
	addw $1000, %dx
	addw $1000, 12(%ebx,%esi,4)
	addw $1000, sym
	addw 12(%ebx,%esi,4), %bx
	addw 12(%ebx,%esi,4), %ax
	addw 12(%ebx,%esi,4), %dx
	addw sym, %bx
	addw sym, %ax
	addw sym, %dx
	addl %ebx, %ebx
	addl %ebx, %eax
	addl %ebx, 12(%ebx,%esi,4)
	addl %ebx, sym
	addl %eax, %ebx
	addl %eax, %eax
	addl %eax, 12(%ebx,%esi,4)
	addl %eax, sym
	addl $1, %ebx
	addl $1, %eax
	addl $1, 12(%ebx,%esi,4)
	addl $1, sym
	addl $3, %ebx
	addl $3, %eax
	addl $3, 12(%ebx,%esi,4)
	addl $3, sym
	addl $100, %ebx
	addl $100, %eax
	addl $100, 12(%ebx,%esi,4)
	addl $100, sym
	addl $-100, %ebx
	addl $-100, %eax
	addl $-100, 12(%ebx,%esi,4)
	addl $-100, sym
	addl $1000, %ebx
	addl $1000, %eax
	addl $1000, 12(%ebx,%esi,4)
	addl $1000, sym
	addl $100000, %ebx
	addl $100000, %eax
	addl $100000, 12(%ebx,%esi,4)
	addl $100000, sym
	addl $sym, %ebx
	addl $sym, %eax
	addl $sym, 12(%ebx,%esi,4)
	addl $sym, sym
	addl 12(%ebx,%esi,4), %ebx
	addl 12(%ebx,%esi,4), %eax
	addl sym, %ebx
	addl sym, %eax
	adc %bl, %bl
	adc %bl, %al
	adc %bl, %cl
	adc %bl, 12(%ebx,%esi,4)
	adc %bl, sym
	adc %al, %bl
	adc %al, %al
	adc %al, %cl
	adc %al, 12(%ebx,%esi,4)
	adc %al, sym
	adc %cl, %bl
	adc %cl, %al
	adc %cl, %cl
	adc %cl, 12(%ebx,%esi,4)
	adc %cl, sym
	adc %bx, %bx
	adc %bx, %ax
	adc %bx, %dx
	adc %bx, 12(%ebx,%esi,4)
	adc %bx, sym
	adc %ax, %bx
	adc %ax, %ax
	adc %ax, %dx
	adc %ax, 12(%ebx,%esi,4)
	adc %ax, sym
	adc %dx, %bx
	adc %dx, %ax
	adc %dx, %dx
	adc %dx, 12(%ebx,%esi,4)
	adc %dx, sym
	adc %ebx, %ebx
	adc %ebx, %eax
	adc %ebx, 12(%ebx,%esi,4)
	adc %ebx, sym
	adc %eax, %ebx
	adc %eax, %eax
	adc %eax, 12(%ebx,%esi,4)
	adc %eax, sym
	adc $1, %bl
	adc $1, %al
	adc $1, %cl
	adc $1, %bx
	adc $1, %ax
	adc $1, %dx
	adc $1, %ebx
	adc $1, %eax
	adc $3, %bl
	adc $3, %al
	adc $3, %cl
	adc $3, %bx
	adc $3, %ax
	adc $3, %dx
	adc $3, %ebx
	adc $3, %eax
	adc $100, %bl
	adc $100, %al
	adc $100, %cl
	adc $100, %bx
	adc $100, %ax
	adc $100, %dx
	adc $100, %ebx
	adc $100, %eax
	adc $-100, %bl
	adc $-100, %al
	adc $-100, %cl
	adc $-100, %bx
	adc $-100, %ax
	adc $-100, %dx
	adc $-100, %ebx
	adc $-100, %eax
	adc $1000, %bx
	adc $1000, %ax
	adc $1000, %dx
	adc $1000, %ebx
	adc $1000, %eax
	adc $100000, %ebx
	adc $100000, %eax
	adc $sym, %ebx
	adc $sym, %eax
	adc 12(%ebx,%esi,4), %bl
	adc 12(%ebx,%esi,4), %al
	adc 12(%ebx,%esi,4), %cl
	adc 12(%ebx,%esi,4), %bx
	adc 12(%ebx,%esi,4), %ax
	adc 12(%ebx,%esi,4), %dx
	adc 12(%ebx,%esi,4), %ebx
	adc 12(%ebx,%esi,4), %eax
	adc sym, %bl
	adc sym, %al
	adc sym, %cl
	adc sym, %bx
	adc sym, %ax
	adc sym, %dx
	adc sym, %ebx
	adc sym, %eax
	adcb %bl, %bl
	adcb %bl, %al
	adcb %bl, %cl
	adcb %bl, 12(%ebx,%esi,4)
	adcb %bl, sym
	adcb %al, %bl
	adcb %al, %al
	adcb %al, %cl
	adcb %al, 12(%ebx,%esi,4)
	adcb %al, sym
	adcb %cl, %bl
	adcb %cl, %al
	adcb %cl, %cl
	adcb %cl, 12(%ebx,%esi,4)
	adcb %cl, sym
	adcb $1, %bl
	adcb $1, %al
	adcb $1, %cl
	adcb $1, 12(%ebx,%esi,4)
	adcb $1, sym
	adcb $3, %bl
	adcb $3, %al
	adcb $3, %cl
	adcb $3, 12(%ebx,%esi,4)
	adcb $3, sym
	adcb $100, %bl
	adcb $100, %al
	adcb $100, %cl
	adcb $100, 12(%ebx,%esi,4)
	adcb $100, sym
	adcb $-100, %bl
	adcb $-100, %al
	adcb $-100, %cl
	adcb $-100, 12(%ebx,%esi,4)
	adcb $-100, sym
	adcb 12(%ebx,%esi,4), %bl
	adcb 12(%ebx,%esi,4), %al
	adcb 12(%ebx,%esi,4), %cl
	adcb sym, %bl
	adcb sym, %al
	adcb sym, %cl
	adcw %bx, %bx
	adcw %bx, %ax
	adcw %bx, %dx
	adcw %bx, 12(%ebx,%esi,4)
	adcw %bx, sym
	adcw %ax, %bx
	adcw %ax, %ax
	adcw %ax, %dx
	adcw %ax, 12(%ebx,%esi,4)
	adcw %ax, sym
	adcw %dx, %bx
	adcw %dx, %ax
	adcw %dx, %dx
	adcw %dx, 12(%ebx,%esi,4)
	adcw %dx, sym
	adcw $1, %bx
	adcw $1, %ax
	adcw $1, %dx
	adcw $1, 12(%ebx,%esi,4)
	adcw $1, sym
	adcw $3, %bx
	adcw $3, %ax
	adcw $3, %dx
	adcw $3, 12(%ebx,%esi,4)
	adcw $3, sym
	adcw $100, %bx
	adcw $100, %ax
	adcw $100, %dx
	adcw $100, 12(%ebx,%esi,4)
	adcw $100, sym
	adcw $-100, %bx
	adcw $-100, %ax
	adcw $-100, %dx
	adcw $-100, 12(%ebx,%esi,4)
	adcw $-100, sym
	adcw $1000, %bx
	adcw $1000, %ax
	adcw $1000, %dx
	adcw $1000, 12(%ebx,%esi,4)
	adcw $1000, sym
	adcw 12(%ebx,%esi,4), %bx
	adcw 12(%ebx,%esi,4), %ax
	adcw 12(%ebx,%esi,4), %dx
	adcw sym, %bx
	adcw sym, %ax
	adcw sym, %dx
	adcl %ebx, %ebx
	adcl %ebx, %eax
	adcl %ebx, 12(%ebx,%esi,4)
	adcl %ebx, sym
	adcl %eax, %ebx
	adcl %eax, %eax
	adcl %eax, 12(%ebx,%esi,4)
	adcl %eax, sym
	adcl $1, %ebx
	adcl $1, %eax
	adcl $1, 12(%ebx,%esi,4)
	adcl $1, sym
	adcl $3, %ebx
	adcl $3, %eax
	adcl $3, 12(%ebx,%esi,4)
	adcl $3, sym
	adcl $100, %ebx
	adcl $100, %eax
	adcl $100, 12(%ebx,%esi,4)
	adcl $100, sym
	adcl $-100, %ebx
	adcl $-100, %eax
	adcl $-100, 12(%ebx,%esi,4)
	adcl $-100, sym
	adcl $1000, %ebx
	adcl $1000, %eax
	adcl $1000, 12(%ebx,%esi,4)
	adcl $1000, sym
	adcl $100000, %ebx
	adcl $100000, %eax
	adcl $100000, 12(%ebx,%esi,4)
	adcl $100000, sym
	adcl $sym, %ebx
	adcl $sym, %eax
	adcl $sym, 12(%ebx,%esi,4)
	adcl $sym, sym
	adcl 12(%ebx,%esi,4), %ebx
	adcl 12(%ebx,%esi,4), %eax
	adcl sym, %ebx
	adcl sym, %eax
	sub %bl, %bl
	sub %bl, %al
	sub %bl, %cl
	sub %bl, 12(%ebx,%esi,4)
	sub %bl, sym
	sub %al, %bl
	sub %al, %al
	sub %al, %cl
	sub %al, 12(%ebx,%esi,4)
	sub %al, sym
	sub %cl, %bl
	sub %cl, %al
	sub %cl, %cl
	sub %cl, 12(%ebx,%esi,4)
	sub %cl, sym
	sub %bx, %bx
	sub %bx, %ax
	sub %bx, %dx
	sub %bx, 12(%ebx,%esi,4)
	sub %bx, sym
	sub %ax, %bx
	sub %ax, %ax
	sub %ax, %dx
	sub %ax, 12(%ebx,%esi,4)
	sub %ax, sym
	sub %dx, %bx
	sub %dx, %ax
	sub %dx, %dx
	sub %dx, 12(%ebx,%esi,4)
	sub %dx, sym
	sub %ebx, %ebx
	sub %ebx, %eax
	sub %ebx, 12(%ebx,%esi,4)
	sub %ebx, sym
	sub %eax, %ebx
	sub %eax, %eax
	sub %eax, 12(%ebx,%esi,4)
	sub %eax, sym
	sub $1, %bl
	sub $1, %al
	sub $1, %cl
	sub $1, %bx
	sub $1, %ax
	sub $1, %dx
	sub $1, %ebx
	sub $1, %eax
	sub $3, %bl
	sub $3, %al
	sub $3, %cl
	sub $3, %bx
	sub $3, %ax
	sub $3, %dx
	sub $3, %ebx
	sub $3, %eax
	sub $100, %bl
	sub $100, %al
	sub $100, %cl
	sub $100, %bx
	sub $100, %ax
	sub $100, %dx
	sub $100, %ebx
	sub $100, %eax
	sub $-100, %bl
	sub $-100, %al
	sub $-100, %cl
	sub $-100, %bx
	sub $-100, %ax
	sub $-100, %dx
	sub $-100, %ebx
	sub $-100, %eax
	sub $1000, %bx
	sub $1000, %ax
	sub $1000, %dx
	sub $1000, %ebx
	sub $1000, %eax
	sub $100000, %ebx
	sub $100000, %eax
	sub $sym, %ebx
	sub $sym, %eax
	sub 12(%ebx,%esi,4), %bl
	sub 12(%ebx,%esi,4), %al
	sub 12(%ebx,%esi,4), %cl
	sub 12(%ebx,%esi,4), %bx
	sub 12(%ebx,%esi,4), %ax
	sub 12(%ebx,%esi,4), %dx
	sub 12(%ebx,%esi,4), %ebx
	sub 12(%ebx,%esi,4), %eax
	sub sym, %bl
	sub sym, %al
	sub sym, %cl
	sub sym, %bx
	sub sym, %ax
	sub sym, %dx
	sub sym, %ebx
	sub sym, %eax
	subb %bl, %bl
	subb %bl, %al
	subb %bl, %cl
	subb %bl, 12(%ebx,%esi,4)
	subb %bl, sym
	subb %al, %bl
	subb %al, %al
	subb %al, %cl
	subb %al, 12(%ebx,%esi,4)
	subb %al, sym
	subb %cl, %bl
	subb %cl, %al
	subb %cl, %cl
	subb %cl, 12(%ebx,%esi,4)
	subb %cl, sym
	subb $1, %bl
	subb $1, %al
	subb $1, %cl
	subb $1, 12(%ebx,%esi,4)
	subb $1, sym
	subb $3, %bl
	subb $3, %al
	subb $3, %cl
	subb $3, 12(%ebx,%esi,4)
	subb $3, sym
	subb $100, %bl
	subb $100, %al
	subb $100, %cl
	subb $100, 12(%ebx,%esi,4)
	subb $100, sym
	subb $-100, %bl
	subb $-100, %al
	subb $-100, %cl
	subb $-100, 12(%ebx,%esi,4)
	subb $-100, sym
	subb 12(%ebx,%esi,4), %bl
	subb 12(%ebx,%esi,4), %al
	subb 12(%ebx,%esi,4), %cl
	subb sym, %bl
	subb sym, %al
	subb sym, %cl
	subw %bx, %bx
	subw %bx, %ax
	subw %bx, %dx
	subw %bx, 12(%ebx,%esi,4)
	subw %bx, sym
	subw %ax, %bx
	subw %ax, %ax
	subw %ax, %dx
	subw %ax, 12(%ebx,%esi,4)
	subw %ax, sym
	subw %dx, %bx
	subw %dx, %ax
	subw %dx, %dx
	subw %dx, 12(%ebx,%esi,4)
	subw %dx, sym
	subw $1, %bx
	subw $1, %ax
	subw $1, %dx
	subw $1, 12(%ebx,%esi,4)
	subw $1, sym
	subw $3, %bx
	subw $3, %ax
	subw $3, %dx
	subw $3, 12(%ebx,%esi,4)
	subw $3, sym
	subw $100, %bx
	subw $100, %ax
	subw $100, %dx
	subw $100, 12(%ebx,%esi,4)
	subw $100, sym
	subw $-100, %bx
	subw $-100, %ax
	subw $-100, %dx
	subw $-100, 12(%ebx,%esi,4)
	subw $-100, sym
	subw $1000, %bx
	subw $1000, %ax
	subw $1000, %dx
	subw $1000, 12(%ebx,%esi,4)
	subw $1000, sym
	subw 12(%ebx,%esi,4), %bx
	subw 12(%ebx,%esi,4), %ax
	subw 12(%ebx,%esi,4), %dx
	subw sym, %bx
	subw sym, %ax
	subw sym, %dx
	subl %ebx, %ebx
	subl %ebx, %eax
	subl %ebx, 12(%ebx,%esi,4)
	subl %ebx, sym
	subl %eax, %ebx
	subl %eax, %eax
	subl %eax, 12(%ebx,%esi,4)
	subl %eax, sym
	subl $1, %ebx
	subl $1, %eax
	subl $1, 12(%ebx,%esi,4)
	subl $1, sym
	subl $3, %ebx
	subl $3, %eax
	subl $3, 12(%ebx,%esi,4)
	subl $3, sym
	subl $100, %ebx
	subl $100, %eax
	subl $100, 12(%ebx,%esi,4)
	subl $100, sym
	subl $-100, %ebx
	subl $-100, %eax
	subl $-100, 12(%ebx,%esi,4)
	subl $-100, sym
	subl $1000, %ebx
	subl $1000, %eax
	subl $1000, 12(%ebx,%esi,4)
	subl $1000, sym
	subl $100000, %ebx
	subl $100000, %eax
	subl $100000, 12(%ebx,%esi,4)
	subl $100000, sym
	subl $sym, %ebx
	subl $sym, %eax
	subl $sym, 12(%ebx,%esi,4)
	subl $sym, sym
	subl 12(%ebx,%esi,4), %ebx
	subl 12(%ebx,%esi,4), %eax
	subl sym, %ebx
	subl sym, %eax
	sbb %bl, %bl
	sbb %bl, %al
	sbb %bl, %cl
	sbb %bl, 12(%ebx,%esi,4)
	sbb %bl, sym
	sbb %al, %bl
	sbb %al, %al
	sbb %al, %cl
	sbb %al, 12(%ebx,%esi,4)
	sbb %al, sym
	sbb %cl, %bl
	sbb %cl, %al
	sbb %cl, %cl
	sbb %cl, 12(%ebx,%esi,4)
	sbb %cl, sym
	sbb %bx, %bx
	sbb %bx, %ax
	sbb %bx, %dx
	sbb %bx, 12(%ebx,%esi,4)
	sbb %bx, sym
	sbb %ax, %bx
	sbb %ax, %ax
	sbb %ax, %dx
	sbb %ax, 12(%ebx,%esi,4)
	sbb %ax, sym
	sbb %dx, %bx
	sbb %dx, %ax
	sbb %dx, %dx
	sbb %dx, 12(%ebx,%esi,4)
	sbb %dx, sym
	sbb %ebx, %ebx
	sbb %ebx, %eax
	sbb %ebx, 12(%ebx,%esi,4)
	sbb %ebx, sym
	sbb %eax, %ebx
	sbb %eax, %eax
	sbb %eax, 12(%ebx,%esi,4)
	sbb %eax, sym
	sbb $1, %bl
	sbb $1, %al
	sbb $1, %cl
	sbb $1, %bx
	sbb $1, %ax
	sbb $1, %dx
	sbb $1, %ebx
	sbb $1, %eax
	sbb $3, %bl
	sbb $3, %al
	sbb $3, %cl
	sbb $3, %bx
	sbb $3, %ax
	sbb $3, %dx
	sbb $3, %ebx
	sbb $3, %eax
	sbb $100, %bl
	sbb $100, %al
	sbb $100, %cl
	sbb $100, %bx
	sbb $100, %ax
	sbb $100, %dx
	sbb $100, %ebx
	sbb $100, %eax
	sbb $-100, %bl
	sbb $-100, %al
	sbb $-100, %cl
	sbb $-100, %bx
	sbb $-100, %ax
	sbb $-100, %dx
	sbb $-100, %ebx
	sbb $-100, %eax
	sbb $1000, %bx
	sbb $1000, %ax
	sbb $1000, %dx
	sbb $1000, %ebx
	sbb $1000, %eax
	sbb $100000, %ebx
	sbb $100000, %eax
	sbb $sym, %ebx
	sbb $sym, %eax
	sbb 12(%ebx,%esi,4), %bl
	sbb 12(%ebx,%esi,4), %al
	sbb 12(%ebx,%esi,4), %cl
	sbb 12(%ebx,%esi,4), %bx
	sbb 12(%ebx,%esi,4), %ax
	sbb 12(%ebx,%esi,4), %dx
	sbb 12(%ebx,%esi,4), %ebx
	sbb 12(%ebx,%esi,4), %eax
	sbb sym, %bl
	sbb sym, %al
	sbb sym, %cl
	sbb sym, %bx
	sbb sym, %ax
	sbb sym, %dx
	sbb sym, %ebx
	sbb sym, %eax
	sbbb %bl, %bl
	sbbb %bl, %al
	sbbb %bl, %cl
	sbbb %bl, 12(%ebx,%esi,4)
	sbbb %bl, sym
	sbbb %al, %bl
	sbbb %al, %al
	sbbb %al, %cl
	sbbb %al, 12(%ebx,%esi,4)
	sbbb %al, sym
	sbbb %cl, %bl
	sbbb %cl, %al
	sbbb %cl, %cl
	sbbb %cl, 12(%ebx,%esi,4)
	sbbb %cl, sym
	sbbb $1, %bl
	sbbb $1, %al
	sbbb $1, %cl
	sbbb $1, 12(%ebx,%esi,4)
	sbbb $1, sym
	sbbb $3, %bl
	sbbb $3, %al
	sbbb $3, %cl
	sbbb $3, 12(%ebx,%esi,4)
	sbbb $3, sym
	sbbb $100, %bl
	sbbb $100, %al
	sbbb $100, %cl
	sbbb $100, 12(%ebx,%esi,4)
	sbbb $100, sym
	sbbb $-100, %bl
	sbbb $-100, %al
	sbbb $-100, %cl
	sbbb $-100, 12(%ebx,%esi,4)
	sbbb $-100, sym
	sbbb 12(%ebx,%esi,4), %bl
	sbbb 12(%ebx,%esi,4), %al
	sbbb 12(%ebx,%esi,4), %cl
	sbbb sym, %bl
	sbbb sym, %al
	sbbb sym, %cl
	sbbw %bx, %bx
	sbbw %bx, %ax
	sbbw %bx, %dx
	sbbw %bx, 12(%ebx,%esi,4)
	sbbw %bx, sym
	sbbw %ax, %bx
	sbbw %ax, %ax
	sbbw %ax, %dx
	sbbw %ax, 12(%ebx,%esi,4)
	sbbw %ax, sym
	sbbw %dx, %bx
	sbbw %dx, %ax
	sbbw %dx, %dx
	sbbw %dx, 12(%ebx,%esi,4)
	sbbw %dx, sym
	sbbw $1, %bx
	sbbw $1, %ax
	sbbw $1, %dx
	sbbw $1, 12(%ebx,%esi,4)
	sbbw $1, sym
	sbbw $3, %bx
	sbbw $3, %ax
	sbbw $3, %dx
	sbbw $3, 12(%ebx,%esi,4)
	sbbw $3, sym
	sbbw $100, %bx
	sbbw $100, %ax
	sbbw $100, %dx
	sbbw $100, 12(%ebx,%esi,4)
	sbbw $100, sym
	sbbw $-100, %bx
	sbbw $-100, %ax
	sbbw $-100, %dx
	sbbw $-100, 12(%ebx,%esi,4)
	sbbw $-100, sym
	sbbw $1000, %bx
	sbbw $1000, %ax
	sbbw $1000, %dx
	sbbw $1000, 12(%ebx,%esi,4)
	sbbw $1000, sym
	sbbw 12(%ebx,%esi,4), %bx
	sbbw 12(%ebx,%esi,4), %ax
	sbbw 12(%ebx,%esi,4), %dx
	sbbw sym, %bx
	sbbw sym, %ax
	sbbw sym, %dx
	sbbl %ebx, %ebx
	sbbl %ebx, %eax
	sbbl %ebx, 12(%ebx,%esi,4)
	sbbl %ebx, sym
	sbbl %eax, %ebx
	sbbl %eax, %eax
	sbbl %eax, 12(%ebx,%esi,4)
	sbbl %eax, sym
	sbbl $1, %ebx
	sbbl $1, %eax
	sbbl $1, 12(%ebx,%esi,4)
	sbbl $1, sym
	sbbl $3, %ebx
	sbbl $3, %eax
	sbbl $3, 12(%ebx,%esi,4)
	sbbl $3, sym
	sbbl $100, %ebx
	sbbl $100, %eax
	sbbl $100, 12(%ebx,%esi,4)
	sbbl $100, sym
	sbbl $-100, %ebx
	sbbl $-100, %eax
	sbbl $-100, 12(%ebx,%esi,4)
	sbbl $-100, sym
	sbbl $1000, %ebx
	sbbl $1000, %eax
	sbbl $1000, 12(%ebx,%esi,4)
	sbbl $1000, sym
	sbbl $100000, %ebx
	sbbl $100000, %eax
	sbbl $100000, 12(%ebx,%esi,4)
	sbbl $100000, sym
	sbbl $sym, %ebx
	sbbl $sym, %eax
	sbbl $sym, 12(%ebx,%esi,4)
	sbbl $sym, sym
	sbbl 12(%ebx,%esi,4), %ebx
	sbbl 12(%ebx,%esi,4), %eax
	sbbl sym, %ebx
	sbbl sym, %eax
	and %bl, %bl
	and %bl, %al
	and %bl, %cl
	and %bl, 12(%ebx,%esi,4)
	and %bl, sym
	and %al, %bl
	and %al, %al
	and %al, %cl
	and %al, 12(%ebx,%esi,4)
	and %al, sym
	and %cl, %bl
	and %cl, %al
	and %cl, %cl
	and %cl, 12(%ebx,%esi,4)
	and %cl, sym
	and %bx, %bx
	and %bx, %ax
	and %bx, %dx
	and %bx, 12(%ebx,%esi,4)
	and %bx, sym
	and %ax, %bx
	and %ax, %ax
	and %ax, %dx
	and %ax, 12(%ebx,%esi,4)
	and %ax, sym
	and %dx, %bx
	and %dx, %ax
	and %dx, %dx
	and %dx, 12(%ebx,%esi,4)
	and %dx, sym
	and %ebx, %ebx
	and %ebx, %eax
	and %ebx, 12(%ebx,%esi,4)
	and %ebx, sym
	and %eax, %ebx
	and %eax, %eax
	and %eax, 12(%ebx,%esi,4)
	and %eax, sym
	and $1, %bl
	and $1, %al
	and $1, %cl
	and $1, %bx
	and $1, %ax
	and $1, %dx
	and $1, %ebx
	and $1, %eax
	and $3, %bl
	and $3, %al
	and $3, %cl
	and $3, %bx
	and $3, %ax
	and $3, %dx
	and $3, %ebx
	and $3, %eax
	and $100, %bl
	and $100, %al
	and $100, %cl
	and $100, %bx
	and $100, %ax
	and $100, %dx
	and $100, %ebx
	and $100, %eax
	and $-100, %bl
	and $-100, %al
	and $-100, %cl
	and $-100, %bx
	and $-100, %ax
	and $-100, %dx
	and $-100, %ebx
	and $-100, %eax
	and $1000, %bx
	and $1000, %ax
	and $1000, %dx
	and $1000, %ebx
	and $1000, %eax
	and $100000, %ebx
	and $100000, %eax
	and $sym, %ebx
	and $sym, %eax
	and 12(%ebx,%esi,4), %bl
	and 12(%ebx,%esi,4), %al
	and 12(%ebx,%esi,4), %cl
	and 12(%ebx,%esi,4), %bx
	and 12(%ebx,%esi,4), %ax
	and 12(%ebx,%esi,4), %dx
	and 12(%ebx,%esi,4), %ebx
	and 12(%ebx,%esi,4), %eax
	and sym, %bl
	and sym, %al
	and sym, %cl
	and sym, %bx
	and sym, %ax
	and sym, %dx
	and sym, %ebx
	and sym, %eax
	andb %bl, %bl
	andb %bl, %al
	andb %bl, %cl
	andb %bl, 12(%ebx,%esi,4)
	andb %bl, sym
	andb %al, %bl
	andb %al, %al
	andb %al, %cl
	andb %al, 12(%ebx,%esi,4)
	andb %al, sym
	andb %cl, %bl
	andb %cl, %al
	andb %cl, %cl
	andb %cl, 12(%ebx,%esi,4)
	andb %cl, sym
	andb $1, %bl
	andb $1, %al
	andb $1, %cl
	andb $1, 12(%ebx,%esi,4)
	andb $1, sym
	andb $3, %bl
	andb $3, %al
	andb $3, %cl
	andb $3, 12(%ebx,%esi,4)
	andb $3, sym
	andb $100, %bl
	andb $100, %al
	andb $100, %cl
	andb $100, 12(%ebx,%esi,4)
	andb $100, sym
	andb $-100, %bl
	andb $-100, %al
	andb $-100, %cl
	andb $-100, 12(%ebx,%esi,4)
	andb $-100, sym
	andb 12(%ebx,%esi,4), %bl
	andb 12(%ebx,%esi,4), %al
	andb 12(%ebx,%esi,4), %cl
	andb sym, %bl
	andb sym, %al
	andb sym, %cl
	andw %bx, %bx
	andw %bx, %ax
	andw %bx, %dx
	andw %bx, 12(%ebx,%esi,4)
	andw %bx, sym
	andw %ax, %bx
	andw %ax, %ax
	andw %ax, %dx
	andw %ax, 12(%ebx,%esi,4)
	andw %ax, sym
	andw %dx, %bx
	andw %dx, %ax
	andw %dx, %dx
	andw %dx, 12(%ebx,%esi,4)
	andw %dx, sym
	andw $1, %bx
	andw $1, %ax
	andw $1, %dx
	andw $1, 12(%ebx,%esi,4)
	andw $1, sym
	andw $3, %bx
	andw $3, %ax
	andw $3, %dx
	andw $3, 12(%ebx,%esi,4)
	andw $3, sym
	andw $100, %bx
	andw $100, %ax
	andw $100, %dx
	andw $100, 12(%ebx,%esi,4)
	andw $100, sym
	andw $-100, %bx
	andw $-100, %ax
	andw $-100, %dx
	andw $-100, 12(%ebx,%esi,4)
	andw $-100, sym
	andw $1000, %bx
	andw $1000, %ax
	andw $1000, %dx
	andw $1000, 12(%ebx,%esi,4)
	andw $1000, sym
	andw 12(%ebx,%esi,4), %bx
	andw 12(%ebx,%esi,4), %ax
	andw 12(%ebx,%esi,4), %dx
	andw sym, %bx
	andw sym, %ax
	andw sym, %dx
	andl %ebx, %ebx
	andl %ebx, %eax
	andl %ebx, 12(%ebx,%esi,4)
	andl %ebx, sym
	andl %eax, %ebx
	andl %eax, %eax
	andl %eax, 12(%ebx,%esi,4)
	andl %eax, sym
	andl $1, %ebx
	andl $1, %eax
	andl $1, 12(%ebx,%esi,4)
	andl $1, sym
	andl $3, %ebx
	andl $3, %eax
	andl $3, 12(%ebx,%esi,4)
	andl $3, sym
	andl $100, %ebx
	andl $100, %eax
	andl $100, 12(%ebx,%esi,4)
	andl $100, sym
	andl $-100, %ebx
	andl $-100, %eax
	andl $-100, 12(%ebx,%esi,4)
	andl $-100, sym
	andl $1000, %ebx
	andl $1000, %eax
	andl $1000, 12(%ebx,%esi,4)
	andl $1000, sym
	andl $100000, %ebx
	andl $100000, %eax
	andl $100000, 12(%ebx,%esi,4)
	andl $100000, sym
	andl $sym, %ebx
	andl $sym, %eax
	andl $sym, 12(%ebx,%esi,4)
	andl $sym, sym
	andl 12(%ebx,%esi,4), %ebx
	andl 12(%ebx,%esi,4), %eax
	andl sym, %ebx
	andl sym, %eax
	or %bl, %bl
	or %bl, %al
	or %bl, %cl
	or %bl, 12(%ebx,%esi,4)
	or %bl, sym
	or %al, %bl
	or %al, %al
	or %al, %cl
	or %al, 12(%ebx,%esi,4)
	or %al, sym
	or %cl, %bl
	or %cl, %al
	or %cl, %cl
	or %cl, 12(%ebx,%esi,4)
	or %cl, sym
	or %bx, %bx
	or %bx, %ax
	or %bx, %dx
	or %bx, 12(%ebx,%esi,4)
	or %bx, sym
	or %ax, %bx
	or %ax, %ax
	or %ax, %dx
	or %ax, 12(%ebx,%esi,4)
	or %ax, sym
	or %dx, %bx
	or %dx, %ax
	or %dx, %dx
	or %dx, 12(%ebx,%esi,4)
	or %dx, sym
	or %ebx, %ebx
	or %ebx, %eax
	or %ebx, 12(%ebx,%esi,4)
	or %ebx, sym
	or %eax, %ebx
	or %eax, %eax
	or %eax, 12(%ebx,%esi,4)
	or %eax, sym
	or $1, %bl
	or $1, %al
	or $1, %cl
	or $1, %bx
	or $1, %ax
	or $1, %dx
	or $1, %ebx
	or $1, %eax
	or $3, %bl
	or $3, %al
	or $3, %cl
	or $3, %bx
	or $3, %ax
	or $3, %dx
	or $3, %ebx
	or $3, %eax
	or $100, %bl
	or $100, %al
	or $100, %cl
	or $100, %bx
	or $100, %ax
	or $100, %dx
	or $100, %ebx
	or $100, %eax
	or $-100, %bl
	or $-100, %al
	or $-100, %cl
	or $-100, %bx
	or $-100, %ax
	or $-100, %dx
	or $-100, %ebx
	or $-100, %eax
	or $1000, %bx
	or $1000, %ax
	or $1000, %dx
	or $1000, %ebx
	or $1000, %eax
	or $100000, %ebx
	or $100000, %eax
	or $sym, %ebx
	or $sym, %eax
	or 12(%ebx,%esi,4), %bl
	or 12(%ebx,%esi,4), %al
	or 12(%ebx,%esi,4), %cl
	or 12(%ebx,%esi,4), %bx
	or 12(%ebx,%esi,4), %ax
	or 12(%ebx,%esi,4), %dx
	or 12(%ebx,%esi,4), %ebx
	or 12(%ebx,%esi,4), %eax
	or sym, %bl
	or sym, %al
	or sym, %cl
	or sym, %bx
	or sym, %ax
	or sym, %dx
	or sym, %ebx
	or sym, %eax
	orb %bl, %bl
	orb %bl, %al
	orb %bl, %cl
	orb %bl, 12(%ebx,%esi,4)
	orb %bl, sym
	orb %al, %bl
	orb %al, %al
	orb %al, %cl
	orb %al, 12(%ebx,%esi,4)
	orb %al, sym
	orb %cl, %bl
	orb %cl, %al
	orb %cl, %cl
	orb %cl, 12(%ebx,%esi,4)
	orb %cl, sym
	orb $1, %bl
	orb $1, %al
	orb $1, %cl
	orb $1, 12(%ebx,%esi,4)
	orb $1, sym
	orb $3, %bl
	orb $3, %al
	orb $3, %cl
	orb $3, 12(%ebx,%esi,4)
	orb $3, sym
	orb $100, %bl
	orb $100, %al
	orb $100, %cl
	orb $100, 12(%ebx,%esi,4)
	orb $100, sym
	orb $-100, %bl
	orb $-100, %al
	orb $-100, %cl
	orb $-100, 12(%ebx,%esi,4)
	orb $-100, sym
	orb 12(%ebx,%esi,4), %bl
	orb 12(%ebx,%esi,4), %al
	orb 12(%ebx,%esi,4), %cl
	orb sym, %bl
	orb sym, %al
	orb sym, %cl
	orw %bx, %bx
	orw %bx, %ax
	orw %bx, %dx
	orw %bx, 12(%ebx,%esi,4)
	orw %bx, sym
	orw %ax, %bx
	orw %ax, %ax
	orw %ax, %dx
	orw %ax, 12(%ebx,%esi,4)
	orw %ax, sym
	orw %dx, %bx
	orw %dx, %ax
	orw %dx, %dx
	orw %dx, 12(%ebx,%esi,4)
	orw %dx, sym
	orw $1, %bx
	orw $1, %ax
	orw $1, %dx
	orw $1, 12(%ebx,%esi,4)
	orw $1, sym
	orw $3, %bx
	orw $3, %ax
	orw $3, %dx
	orw $3, 12(%ebx,%esi,4)
	orw $3, sym
	orw $100, %bx
	orw $100, %ax
	orw $100, %dx
	orw $100, 12(%ebx,%esi,4)
	orw $100, sym
	orw $-100, %bx
	orw $-100, %ax
	orw $-100, %dx
	orw $-100, 12(%ebx,%esi,4)
	orw $-100, sym
	orw $1000, %bx
	orw $1000, %ax
	orw $1000, %dx
	orw $1000, 12(%ebx,%esi,4)
	orw $1000, sym
	orw 12(%ebx,%esi,4), %bx
	orw 12(%ebx,%esi,4), %ax
	orw 12(%ebx,%esi,4), %dx
	orw sym, %bx
	orw sym, %ax
	orw sym, %dx
	orl %ebx, %ebx
	orl %ebx, %eax
	orl %ebx, 12(%ebx,%esi,4)
	orl %ebx, sym
	orl %eax, %ebx
	orl %eax, %eax
	orl %eax, 12(%ebx,%esi,4)
	orl %eax, sym
	orl $1, %ebx
	orl $1, %eax
	orl $1, 12(%ebx,%esi,4)
	orl $1, sym
	orl $3, %ebx
	orl $3, %eax
	orl $3, 12(%ebx,%esi,4)
	orl $3, sym
	orl $100, %ebx
	orl $100, %eax
	orl $100, 12(%ebx,%esi,4)
	orl $100, sym
	orl $-100, %ebx
	orl $-100, %eax
	orl $-100, 12(%ebx,%esi,4)
	orl $-100, sym
	orl $1000, %ebx
	orl $1000, %eax
	orl $1000, 12(%ebx,%esi,4)
	orl $1000, sym
	orl $100000, %ebx
	orl $100000, %eax
	orl $100000, 12(%ebx,%esi,4)
	orl $100000, sym
	orl $sym, %ebx
	orl $sym, %eax
	orl $sym, 12(%ebx,%esi,4)
	orl $sym, sym
	orl 12(%ebx,%esi,4), %ebx
	orl 12(%ebx,%esi,4), %eax
	orl sym, %ebx
	orl sym, %eax
	xor %bl, %bl
	xor %bl, %al
	xor %bl, %cl
	xor %bl, 12(%ebx,%esi,4)
	xor %bl, sym
	xor %al, %bl
	xor %al, %al
	xor %al, %cl
	xor %al, 12(%ebx,%esi,4)
	xor %al, sym
	xor %cl, %bl
	xor %cl, %al
	xor %cl, %cl
	xor %cl, 12(%ebx,%esi,4)
	xor %cl, sym
	xor %bx, %bx
	xor %bx, %ax
	xor %bx, %dx
	xor %bx, 12(%ebx,%esi,4)
	xor %bx, sym
	xor %ax, %bx
	xor %ax, %ax
	xor %ax, %dx
	xor %ax, 12(%ebx,%esi,4)
	xor %ax, sym
	xor %dx, %bx
	xor %dx, %ax
	xor %dx, %dx
	xor %dx, 12(%ebx,%esi,4)
	xor %dx, sym
	xor %ebx, %ebx
	xor %ebx, %eax
	xor %ebx, 12(%ebx,%esi,4)
	xor %ebx, sym
	xor %eax, %ebx
	xor %eax, %eax
	xor %eax, 12(%ebx,%esi,4)
	xor %eax, sym
	xor $1, %bl
	xor $1, %al
	xor $1, %cl
	xor $1, %bx
	xor $1, %ax
	xor $1, %dx
	xor $1, %ebx
	xor $1, %eax
	xor $3, %bl
	xor $3, %al
	xor $3, %cl
	xor $3, %bx
	xor $3, %ax
	xor $3, %dx
	xor $3, %ebx
	xor $3, %eax
	xor $100, %bl
	xor $100, %al
	xor $100, %cl
	xor $100, %bx
	xor $100, %ax
	xor $100, %dx
	xor $100, %ebx
	xor $100, %eax
	xor $-100, %bl
	xor $-100, %al
	xor $-100, %cl
	xor $-100, %bx
	xor $-100, %ax
	xor $-100, %dx
	xor $-100, %ebx
	xor $-100, %eax
	xor $1000, %bx
	xor $1000, %ax
	xor $1000, %dx
	xor $1000, %ebx
	xor $1000, %eax
	xor $100000, %ebx
	xor $100000, %eax
	xor $sym, %ebx
	xor $sym, %eax
	xor 12(%ebx,%esi,4), %bl
	xor 12(%ebx,%esi,4), %al
	xor 12(%ebx,%esi,4), %cl
	xor 12(%ebx,%esi,4), %bx
	xor 12(%ebx,%esi,4), %ax
	xor 12(%ebx,%esi,4), %dx
	xor 12(%ebx,%esi,4), %ebx
	xor 12(%ebx,%esi,4), %eax
	xor sym, %bl
	xor sym, %al
	xor sym, %cl
	xor sym, %bx
	xor sym, %ax
	xor sym, %dx
	xor sym, %ebx
	xor sym, %eax
	xorb %bl, %bl
	xorb %bl, %al
	xorb %bl, %cl
	xorb %bl, 12(%ebx,%esi,4)
	xorb %bl, sym
	xorb %al, %bl
	xorb %al, %al
	xorb %al, %cl
	xorb %al, 12(%ebx,%esi,4)
	xorb %al, sym
	xorb %cl, %bl
	xorb %cl, %al
	xorb %cl, %cl
	xorb %cl, 12(%ebx,%esi,4)
	xorb %cl, sym
	xorb $1, %bl
	xorb $1, %al
	xorb $1, %cl
	xorb $1, 12(%ebx,%esi,4)
	xorb $1, sym
	xorb $3, %bl
	xorb $3, %al
	xorb $3, %cl
	xorb $3, 12(%ebx,%esi,4)
	xorb $3, sym
	xorb $100, %bl
	xorb $100, %al
	xorb $100, %cl
	xorb $100, 12(%ebx,%esi,4)
	xorb $100, sym
	xorb $-100, %bl
	xorb $-100, %al
	xorb $-100, %cl
	xorb $-100, 12(%ebx,%esi,4)
	xorb $-100, sym
	xorb 12(%ebx,%esi,4), %bl
	xorb 12(%ebx,%esi,4), %al
	xorb 12(%ebx,%esi,4), %cl
	xorb sym, %bl
	xorb sym, %al
	xorb sym, %cl
	xorw %bx, %bx
	xorw %bx, %ax
	xorw %bx, %dx
	xorw %bx, 12(%ebx,%esi,4)
	xorw %bx, sym
	xorw %ax, %bx
	xorw %ax, %ax
	xorw %ax, %dx
	xorw %ax, 12(%ebx,%esi,4)
	xorw %ax, sym
	xorw %dx, %bx
	xorw %dx, %ax
	xorw %dx, %dx
	xorw %dx, 12(%ebx,%esi,4)
	xorw %dx, sym
	xorw $1, %bx
	xorw $1, %ax
	xorw $1, %dx
	xorw $1, 12(%ebx,%esi,4)
	xorw $1, sym
	xorw $3, %bx
	xorw $3, %ax
	xorw $3, %dx
	xorw $3, 12(%ebx,%esi,4)
	xorw $3, sym
	xorw $100, %bx
	xorw $100, %ax
	xorw $100, %dx
	xorw $100, 12(%ebx,%esi,4)
	xorw $100, sym
	xorw $-100, %bx
	xorw $-100, %ax
	xorw $-100, %dx
	xorw $-100, 12(%ebx,%esi,4)
	xorw $-100, sym
	xorw $1000, %bx
	xorw $1000, %ax
	xorw $1000, %dx
	xorw $1000, 12(%ebx,%esi,4)
	xorw $1000, sym
	xorw 12(%ebx,%esi,4), %bx
	xorw 12(%ebx,%esi,4), %ax
	xorw 12(%ebx,%esi,4), %dx
	xorw sym, %bx
	xorw sym, %ax
	xorw sym, %dx
	xorl %ebx, %ebx
	xorl %ebx, %eax
	xorl %ebx, 12(%ebx,%esi,4)
	xorl %ebx, sym
	xorl %eax, %ebx
	xorl %eax, %eax
	xorl %eax, 12(%ebx,%esi,4)
	xorl %eax, sym
	xorl $1, %ebx
	xorl $1, %eax
	xorl $1, 12(%ebx,%esi,4)
	xorl $1, sym
	xorl $3, %ebx
	xorl $3, %eax
	xorl $3, 12(%ebx,%esi,4)
	xorl $3, sym
	xorl $100, %ebx
	xorl $100, %eax
	xorl $100, 12(%ebx,%esi,4)
	xorl $100, sym
	xorl $-100, %ebx
	xorl $-100, %eax
	xorl $-100, 12(%ebx,%esi,4)
	xorl $-100, sym
	xorl $1000, %ebx
	xorl $1000, %eax
	xorl $1000, 12(%ebx,%esi,4)
	xorl $1000, sym
	xorl $100000, %ebx
	xorl $100000, %eax
	xorl $100000, 12(%ebx,%esi,4)
	xorl $100000, sym
	xorl $sym, %ebx
	xorl $sym, %eax
	xorl $sym, 12(%ebx,%esi,4)
	xorl $sym, sym
	xorl 12(%ebx,%esi,4), %ebx
	xorl 12(%ebx,%esi,4), %eax
	xorl sym, %ebx
	xorl sym, %eax
	cmp %bl, %bl
	cmp %bl, %al
	cmp %bl, %cl
	cmp %bl, 12(%ebx,%esi,4)
	cmp %bl, sym
	cmp %al, %bl
	cmp %al, %al
	cmp %al, %cl
	cmp %al, 12(%ebx,%esi,4)
	cmp %al, sym
	cmp %cl, %bl
	cmp %cl, %al
	cmp %cl, %cl
	cmp %cl, 12(%ebx,%esi,4)
	cmp %cl, sym
	cmp %bx, %bx
	cmp %bx, %ax
	cmp %bx, %dx
	cmp %bx, 12(%ebx,%esi,4)
	cmp %bx, sym
	cmp %ax, %bx
	cmp %ax, %ax
	cmp %ax, %dx
	cmp %ax, 12(%ebx,%esi,4)
	cmp %ax, sym
	cmp %dx, %bx
	cmp %dx, %ax
	cmp %dx, %dx
	cmp %dx, 12(%ebx,%esi,4)
	cmp %dx, sym
	cmp %ebx, %ebx
	cmp %ebx, %eax
	cmp %ebx, 12(%ebx,%esi,4)
	cmp %ebx, sym
	cmp %eax, %ebx
	cmp %eax, %eax
	cmp %eax, 12(%ebx,%esi,4)
	cmp %eax, sym
	cmp $1, %bl
	cmp $1, %al
	cmp $1, %cl
	cmp $1, %bx
	cmp $1, %ax
	cmp $1, %dx
	cmp $1, %ebx
	cmp $1, %eax
	cmp $3, %bl
	cmp $3, %al
	cmp $3, %cl
	cmp $3, %bx
	cmp $3, %ax
	cmp $3, %dx
	cmp $3, %ebx
	cmp $3, %eax
	cmp $100, %bl
	cmp $100, %al
	cmp $100, %cl
	cmp $100, %bx
	cmp $100, %ax
	cmp $100, %dx
	cmp $100, %ebx
	cmp $100, %eax
	cmp $-100, %bl
	cmp $-100, %al
	cmp $-100, %cl
	cmp $-100, %bx
	cmp $-100, %ax
	cmp $-100, %dx
	cmp $-100, %ebx
	cmp $-100, %eax
	cmp $1000, %bx
	cmp $1000, %ax
	cmp $1000, %dx
	cmp $1000, %ebx
	cmp $1000, %eax
	cmp $100000, %ebx
	cmp $100000, %eax
	cmp $sym, %ebx
	cmp $sym, %eax
	cmp 12(%ebx,%esi,4), %bl
	cmp 12(%ebx,%esi,4), %al
	cmp 12(%ebx,%esi,4), %cl
	cmp 12(%ebx,%esi,4), %bx
	cmp 12(%ebx,%esi,4), %ax
	cmp 12(%ebx,%esi,4), %dx
	cmp 12(%ebx,%esi,4), %ebx
	cmp 12(%ebx,%esi,4), %eax
	cmp sym, %bl
	cmp sym, %al
	cmp sym, %cl
	cmp sym, %bx
	cmp sym, %ax
	cmp sym, %dx
	cmp sym, %ebx
	cmp sym, %eax
	cmpb %bl, %bl
	cmpb %bl, %al
	cmpb %bl, %cl
	cmpb %bl, 12(%ebx,%esi,4)
	cmpb %bl, sym
	cmpb %al, %bl
	cmpb %al, %al
	cmpb %al, %cl
	cmpb %al, 12(%ebx,%esi,4)
	cmpb %al, sym
	cmpb %cl, %bl
	cmpb %cl, %al
	cmpb %cl, %cl
	cmpb %cl, 12(%ebx,%esi,4)
	cmpb %cl, sym
	cmpb $1, %bl
	cmpb $1, %al
	cmpb $1, %cl
	cmpb $1, 12(%ebx,%esi,4)
	cmpb $1, sym
	cmpb $3, %bl
	cmpb $3, %al
	cmpb $3, %cl
	cmpb $3, 12(%ebx,%esi,4)
	cmpb $3, sym
	cmpb $100, %bl
	cmpb $100, %al
	cmpb $100, %cl
	cmpb $100, 12(%ebx,%esi,4)
	cmpb $100, sym
	cmpb $-100, %bl
	cmpb $-100, %al
	cmpb $-100, %cl
	cmpb $-100, 12(%ebx,%esi,4)
	cmpb $-100, sym
	cmpb 12(%ebx,%esi,4), %bl
	cmpb 12(%ebx,%esi,4), %al
	cmpb 12(%ebx,%esi,4), %cl
	cmpb sym, %bl
	cmpb sym, %al
	cmpb sym, %cl
	cmpw %bx, %bx
	cmpw %bx, %ax
	cmpw %bx, %dx
	cmpw %bx, 12(%ebx,%esi,4)
	cmpw %bx, sym
	cmpw %ax, %bx
	cmpw %ax, %ax
	cmpw %ax, %dx
	cmpw %ax, 12(%ebx,%esi,4)
	cmpw %ax, sym
	cmpw %dx, %bx
	cmpw %dx, %ax
	cmpw %dx, %dx
	cmpw %dx, 12(%ebx,%esi,4)
	cmpw %dx, sym
	cmpw $1, %bx
	cmpw $1, %ax
	cmpw $1, %dx
	cmpw $1, 12(%ebx,%esi,4)
	cmpw $1, sym
	cmpw $3, %bx
	cmpw $3, %ax
	cmpw $3, %dx
	cmpw $3, 12(%ebx,%esi,4)
	cmpw $3, sym
	cmpw $100, %bx
	cmpw $100, %ax
	cmpw $100, %dx
	cmpw $100, 12(%ebx,%esi,4)
	cmpw $100, sym
	cmpw $-100, %bx
	cmpw $-100, %ax
	cmpw $-100, %dx
	cmpw $-100, 12(%ebx,%esi,4)
	cmpw $-100, sym
	cmpw $1000, %bx
	cmpw $1000, %ax
	cmpw $1000, %dx
	cmpw $1000, 12(%ebx,%esi,4)
	cmpw $1000, sym
	cmpw 12(%ebx,%esi,4), %bx
	cmpw 12(%ebx,%esi,4), %ax
	cmpw 12(%ebx,%esi,4), %dx
	cmpw sym, %bx
	cmpw sym, %ax
	cmpw sym, %dx
	cmpl %ebx, %ebx
	cmpl %ebx, %eax
	cmpl %ebx, 12(%ebx,%esi,4)
	cmpl %ebx, sym
	cmpl %eax, %ebx
	cmpl %eax, %eax
	cmpl %eax, 12(%ebx,%esi,4)
	cmpl %eax, sym
	cmpl $1, %ebx
	cmpl $1, %eax
	cmpl $1, 12(%ebx,%esi,4)
	cmpl $1, sym
	cmpl $3, %ebx
	cmpl $3, %eax
	cmpl $3, 12(%ebx,%esi,4)
	cmpl $3, sym
	cmpl $100, %ebx
	cmpl $100, %eax
	cmpl $100, 12(%ebx,%esi,4)
	cmpl $100, sym
	cmpl $-100, %ebx
	cmpl $-100, %eax
	cmpl $-100, 12(%ebx,%esi,4)
	cmpl $-100, sym
	cmpl $1000, %ebx
	cmpl $1000, %eax
	cmpl $1000, 12(%ebx,%esi,4)
	cmpl $1000, sym
	cmpl $100000, %ebx
	cmpl $100000, %eax
	cmpl $100000, 12(%ebx,%esi,4)
	cmpl $100000, sym
	cmpl $sym, %ebx
	cmpl $sym, %eax
	cmpl $sym, 12(%ebx,%esi,4)
	cmpl $sym, sym
	cmpl 12(%ebx,%esi,4), %ebx
	cmpl 12(%ebx,%esi,4), %eax
	cmpl sym, %ebx
	cmpl sym, %eax
	test %bl, %bl
	test %bl, %al
	test %bl, %cl
	test %bl, 12(%ebx,%esi,4)
	test %bl, sym
	test %al, %bl
	test %al, %al
	test %al, %cl
	test %al, 12(%ebx,%esi,4)
	test %al, sym
	test %cl, %bl
	test %cl, %al
	test %cl, %cl
	test %cl, 12(%ebx,%esi,4)
	test %cl, sym
	test %bx, %bx
	test %bx, %ax
	test %bx, %dx
	test %bx, 12(%ebx,%esi,4)
	test %bx, sym
	test %ax, %bx
	test %ax, %ax
	test %ax, %dx
	test %ax, 12(%ebx,%esi,4)
	test %ax, sym
	test %dx, %bx
	test %dx, %ax
	test %dx, %dx
	test %dx, 12(%ebx,%esi,4)
	test %dx, sym
	test %ebx, %ebx
	test %ebx, %eax
	test %ebx, 12(%ebx,%esi,4)
	test %ebx, sym
	test %eax, %ebx
	test %eax, %eax
	test %eax, 12(%ebx,%esi,4)
	test %eax, sym
	test $1, %bl
	test $1, %al
	test $1, %cl
	test $1, %bx
	test $1, %ax
	test $1, %dx
	test $1, %ebx
	test $1, %eax
	test $3, %bl
	test $3, %al
	test $3, %cl
	test $3, %bx
	test $3, %ax
	test $3, %dx
	test $3, %ebx
	test $3, %eax
	test $100, %bl
	test $100, %al
	test $100, %cl
	test $100, %bx
	test $100, %ax
	test $100, %dx
	test $100, %ebx
	test $100, %eax
	test $-100, %bl
	test $-100, %al
	test $-100, %cl
	test $-100, %bx
	test $-100, %ax
	test $-100, %dx
	test $-100, %ebx
	test $-100, %eax
	test $1000, %bx
	test $1000, %ax
	test $1000, %dx
	test $1000, %ebx
	test $1000, %eax
	test $100000, %ebx
	test $100000, %eax
	test $sym, %ebx
	test $sym, %eax
	test 12(%ebx,%esi,4), %bl
	test 12(%ebx,%esi,4), %al
	test 12(%ebx,%esi,4), %cl
	test 12(%ebx,%esi,4), %bx
	test 12(%ebx,%esi,4), %ax
	test 12(%ebx,%esi,4), %dx
	test 12(%ebx,%esi,4), %ebx
	test 12(%ebx,%esi,4), %eax
	test sym, %bl
	test sym, %al
	test sym, %cl
	test sym, %bx
	test sym, %ax
	test sym, %dx
	test sym, %ebx
	test sym, %eax
	testb %bl, %bl
	testb %bl, %al
	testb %bl, %cl
	testb %bl, 12(%ebx,%esi,4)
	testb %bl, sym
	testb %al, %bl
	testb %al, %al
	testb %al, %cl
	testb %al, 12(%ebx,%esi,4)
	testb %al, sym
	testb %cl, %bl
	testb %cl, %al
	testb %cl, %cl
	testb %cl, 12(%ebx,%esi,4)
	testb %cl, sym
	testb $1, %bl
	testb $1, %al
	testb $1, %cl
	testb $1, 12(%ebx,%esi,4)
	testb $1, sym
	testb $3, %bl
	testb $3, %al
	testb $3, %cl
	testb $3, 12(%ebx,%esi,4)
	testb $3, sym
	testb $100, %bl
	testb $100, %al
	testb $100, %cl
	testb $100, 12(%ebx,%esi,4)
	testb $100, sym
	testb $-100, %bl
	testb $-100, %al
	testb $-100, %cl
	testb $-100, 12(%ebx,%esi,4)
	testb $-100, sym
	testb 12(%ebx,%esi,4), %bl
	testb 12(%ebx,%esi,4), %al
	testb 12(%ebx,%esi,4), %cl
	testb sym, %bl
	testb sym, %al
	testb sym, %cl
	testw %bx, %bx
	testw %bx, %ax
	testw %bx, %dx
	testw %bx, 12(%ebx,%esi,4)
	testw %bx, sym
	testw %ax, %bx
	testw %ax, %ax
	testw %ax, %dx
	testw %ax, 12(%ebx,%esi,4)
	testw %ax, sym
	testw %dx, %bx
	testw %dx, %ax
	testw %dx, %dx
	testw %dx, 12(%ebx,%esi,4)
	testw %dx, sym
	testw $1, %bx
	testw $1, %ax
	testw $1, %dx
	testw $1, 12(%ebx,%esi,4)
	testw $1, sym
	testw $3, %bx
	testw $3, %ax
	testw $3, %dx
	testw $3, 12(%ebx,%esi,4)
	testw $3, sym
	testw $100, %bx
	testw $100, %ax
	testw $100, %dx
	testw $100, 12(%ebx,%esi,4)
	testw $100, sym
	testw $-100, %bx
	testw $-100, %ax
	testw $-100, %dx
	testw $-100, 12(%ebx,%esi,4)
	testw $-100, sym
	testw $1000, %bx
	testw $1000, %ax
	testw $1000, %dx
	testw $1000, 12(%ebx,%esi,4)
	testw $1000, sym
	testw 12(%ebx,%esi,4), %bx
	testw 12(%ebx,%esi,4), %ax
	testw 12(%ebx,%esi,4), %dx
	testw sym, %bx
	testw sym, %ax
	testw sym, %dx
	testl %ebx, %ebx
	testl %ebx, %eax
	testl %ebx, 12(%ebx,%esi,4)
	testl %ebx, sym
	testl %eax, %ebx
	testl %eax, %eax
	testl %eax, 12(%ebx,%esi,4)
	testl %eax, sym
	testl $1, %ebx
	testl $1, %eax
	testl $1, 12(%ebx,%esi,4)
	testl $1, sym
	testl $3, %ebx
	testl $3, %eax
	testl $3, 12(%ebx,%esi,4)
	testl $3, sym
	testl $100, %ebx
	testl $100, %eax
	testl $100, 12(%ebx,%esi,4)
	testl $100, sym
	testl $-100, %ebx
	testl $-100, %eax
	testl $-100, 12(%ebx,%esi,4)
	testl $-100, sym
	testl $1000, %ebx
	testl $1000, %eax
	testl $1000, 12(%ebx,%esi,4)
	testl $1000, sym
	testl $100000, %ebx
	testl $100000, %eax
	testl $100000, 12(%ebx,%esi,4)
	testl $100000, sym
	testl $sym, %ebx
	testl $sym, %eax
	testl $sym, 12(%ebx,%esi,4)
	testl $sym, sym
	testl 12(%ebx,%esi,4), %ebx
	testl 12(%ebx,%esi,4), %eax
	testl sym, %ebx
	testl sym, %eax
	imul %bl
	imul %al
	imul %cl
	imul %bx
	imul %bx, %bx
	imul %bx, %ax
	imul %bx, %dx
	imul %ax
	imul %ax, %bx
	imul %ax, %ax
	imul %ax, %dx
	imul %dx
	imul %dx, %bx
	imul %dx, %ax
	imul %dx, %dx
	imul %ebx
	imul %ebx, %ebx
	imul %ebx, %eax
	imul %eax
	imul %eax, %ebx
	imul %eax, %eax
	imul $1, %bx
	imul $1, %ax
	imul $1, %dx
	imul $1, %ebx
	imul $1, %eax
	imul $3, %bx
	imul $3, %ax
	imul $3, %dx
	imul $3, %ebx
	imul $3, %eax
	imul $100, %bx
	imul $100, %ax
	imul $100, %dx
	imul $100, %ebx
	imul $100, %eax
	imul $-100, %bx
	imul $-100, %ax
	imul $-100, %dx
	imul $-100, %ebx
	imul $-100, %eax
	imul $1000, %bx
	imul $1000, %ax
	imul $1000, %dx
	imul $1000, %ebx
	imul $1000, %eax
	imul $100000, %ebx
	imul $100000, %eax
	imul $sym, %ebx
	imul $sym, %eax
	imul 12(%ebx,%esi,4), %bx
	imul 12(%ebx,%esi,4), %ax
	imul 12(%ebx,%esi,4), %dx
	imul 12(%ebx,%esi,4), %ebx
	imul 12(%ebx,%esi,4), %eax
	imul sym, %bx
	imul sym, %ax
	imul sym, %dx
	imul sym, %ebx
	imul sym, %eax
	imulb %bl
	imulb %al
	imulb %cl
	imulb 12(%ebx,%esi,4)
	imulb sym
	imulw %bx
	imulw %bx, %bx
	imulw %bx, %ax
	imulw %bx, %dx
	imulw %ax
	imulw %ax, %bx
	imulw %ax, %ax
	imulw %ax, %dx
	imulw %dx
	imulw %dx, %bx
	imulw %dx, %ax
	imulw %dx, %dx
	imulw $1, %bx
	imulw $1, %ax
	imulw $1, %dx
	imulw $3, %bx
	imulw $3, %ax
	imulw $3, %dx
	imulw $100, %bx
	imulw $100, %ax
	imulw $100, %dx
	imulw $-100, %bx
	imulw $-100, %ax
	imulw $-100, %dx
	imulw $1000, %bx
	imulw $1000, %ax
	imulw $1000, %dx
	imulw 12(%ebx,%esi,4)
	imulw 12(%ebx,%esi,4), %bx
	imulw 12(%ebx,%esi,4), %ax
	imulw 12(%ebx,%esi,4), %dx
	imulw sym
	imulw sym, %bx
	imulw sym, %ax
	imulw sym, %dx
	imull %ebx
	imull %ebx, %ebx
	imull %ebx, %eax
	imull %eax
	imull %eax, %ebx
	imull %eax, %eax
	imull $1, %ebx
	imull $1, %eax
	imull $3, %ebx
	imull $3, %eax
	imull $100, %ebx
	imull $100, %eax
	imull $-100, %ebx
	imull $-100, %eax
	imull $1000, %ebx
	imull $1000, %eax
	imull $100000, %ebx
	imull $100000, %eax
	imull $sym, %ebx
	imull $sym, %eax
	imull 12(%ebx,%esi,4)
	imull 12(%ebx,%esi,4), %ebx
	imull 12(%ebx,%esi,4), %eax
	imull sym
	imull sym, %ebx
	imull sym, %eax
	shl %bl
	shl %al
	shl %cl
	shl %cl, %bl
	shl %cl, %al
	shl %cl, %cl
	shl %cl, %bx
	shl %cl, %ax
	shl %cl, %dx
	shl %cl, %ebx
	shl %cl, %eax
	shl %bx
	shl %ax
	shl %dx
	shl %ebx
	shl %eax
	shl $1, %bl
	shl $1, %al
	shl $1, %cl
	shl $1, %bx
	shl $1, %ax
	shl $1, %dx
	shl $1, %ebx
	shl $1, %eax
	shl $3, %bl
	shl $3, %al
	shl $3, %cl
	shl $3, %bx
	shl $3, %ax
	shl $3, %dx
	shl $3, %ebx
	shl $3, %eax
	shl $100, %bl
	shl $100, %al
	shl $100, %cl
	shl $100, %bx
	shl $100, %ax
	shl $100, %dx
	shl $100, %ebx
	shl $100, %eax
	shl $-100, %bl
	shl $-100, %al
	shl $-100, %cl
	shl $-100, %bx
	shl $-100, %ax
	shl $-100, %dx
	shl $-100, %ebx
	shl $-100, %eax
	shlb %bl
	shlb %al
	shlb %cl
	shlb %cl, %bl
	shlb %cl, %al
	shlb %cl, %cl
	shlb %cl, 12(%ebx,%esi,4)
	shlb %cl, sym
	shlb $1, %bl
	shlb $1, %al
	shlb $1, %cl
	shlb $1, 12(%ebx,%esi,4)
	shlb $1, sym
	shlb $3, %bl
	shlb $3, %al
	shlb $3, %cl
	shlb $3, 12(%ebx,%esi,4)
	shlb $3, sym
	shlb $100, %bl
	shlb $100, %al
	shlb $100, %cl
	shlb $100, 12(%ebx,%esi,4)
	shlb $100, sym
	shlb $-100, %bl
	shlb $-100, %al
	shlb $-100, %cl
	shlb $-100, 12(%ebx,%esi,4)
	shlb $-100, sym
	shlb 12(%ebx,%esi,4)
	shlb sym
	shlw %cl, %bx
	shlw %cl, %ax
	shlw %cl, %dx
	shlw %cl, 12(%ebx,%esi,4)
	shlw %cl, sym
	shlw %bx
	shlw %ax
	shlw %dx
	shlw $1, %bx
	shlw $1, %ax
	shlw $1, %dx
	shlw $1, 12(%ebx,%esi,4)
	shlw $1, sym
	shlw $3, %bx
	shlw $3, %ax
	shlw $3, %dx
	shlw $3, 12(%ebx,%esi,4)
	shlw $3, sym
	shlw $100, %bx
	shlw $100, %ax
	shlw $100, %dx
	shlw $100, 12(%ebx,%esi,4)
	shlw $100, sym
	shlw $-100, %bx
	shlw $-100, %ax
	shlw $-100, %dx
	shlw $-100, 12(%ebx,%esi,4)
	shlw $-100, sym
	shlw 12(%ebx,%esi,4)
	shlw sym
	shll %cl, %ebx
	shll %cl, %eax
	shll %cl, 12(%ebx,%esi,4)
	shll %cl, sym
	shll %ebx
	shll %eax
	shll $1, %ebx
	shll $1, %eax
	shll $1, 12(%ebx,%esi,4)
	shll $1, sym
	shll $3, %ebx
	shll $3, %eax
	shll $3, 12(%ebx,%esi,4)
	shll $3, sym
	shll $100, %ebx
	shll $100, %eax
	shll $100, 12(%ebx,%esi,4)
	shll $100, sym
	shll $-100, %ebx
	shll $-100, %eax
	shll $-100, 12(%ebx,%esi,4)
	shll $-100, sym
	shll 12(%ebx,%esi,4)
	shll sym
	sal %bl
	sal %al
	sal %cl
	sal %cl, %bl
	sal %cl, %al
	sal %cl, %cl
	sal %cl, %bx
	sal %cl, %ax
	sal %cl, %dx
	sal %cl, %ebx
	sal %cl, %eax
	sal %bx
	sal %ax
	sal %dx
	sal %ebx
	sal %eax
	sal $1, %bl
	sal $1, %al
	sal $1, %cl
	sal $1, %bx
	sal $1, %ax
	sal $1, %dx
	sal $1, %ebx
	sal $1, %eax
	sal $3, %bl
	sal $3, %al
	sal $3, %cl
	sal $3, %bx
	sal $3, %ax
	sal $3, %dx
	sal $3, %ebx
	sal $3, %eax
	sal $100, %bl
	sal $100, %al
	sal $100, %cl
	sal $100, %bx
	sal $100, %ax
	sal $100, %dx
	sal $100, %ebx
	sal $100, %eax
	sal $-100, %bl
	sal $-100, %al
	sal $-100, %cl
	sal $-100, %bx
	sal $-100, %ax
	sal $-100, %dx
	sal $-100, %ebx
	sal $-100, %eax
	salb %bl
	salb %al
	salb %cl
	salb %cl, %bl
	salb %cl, %al
	salb %cl, %cl
	salb %cl, 12(%ebx,%esi,4)
	salb %cl, sym
	salb $1, %bl
	salb $1, %al
	salb $1, %cl
	salb $1, 12(%ebx,%esi,4)
	salb $1, sym
	salb $3, %bl
	salb $3, %al
	salb $3, %cl
	salb $3, 12(%ebx,%esi,4)
	salb $3, sym
	salb $100, %bl
	salb $100, %al
	salb $100, %cl
	salb $100, 12(%ebx,%esi,4)
	salb $100, sym
	salb $-100, %bl
	salb $-100, %al
	salb $-100, %cl
	salb $-100, 12(%ebx,%esi,4)
	salb $-100, sym
	salb 12(%ebx,%esi,4)
	salb sym
	salw %cl, %bx
	salw %cl, %ax
	salw %cl, %dx
	salw %cl, 12(%ebx,%esi,4)
	salw %cl, sym
	salw %bx
	salw %ax
	salw %dx
	salw $1, %bx
	salw $1, %ax
	salw $1, %dx
	salw $1, 12(%ebx,%esi,4)
	salw $1, sym
	salw $3, %bx
	salw $3, %ax
	salw $3, %dx
	salw $3, 12(%ebx,%esi,4)
	salw $3, sym
	salw $100, %bx
	salw $100, %ax
	salw $100, %dx
	salw $100, 12(%ebx,%esi,4)
	salw $100, sym
	salw $-100, %bx
	salw $-100, %ax
	salw $-100, %dx
	salw $-100, 12(%ebx,%esi,4)
	salw $-100, sym
	salw 12(%ebx,%esi,4)
	salw sym
	sall %cl, %ebx
	sall %cl, %eax
	sall %cl, 12(%ebx,%esi,4)
	sall %cl, sym
	sall %ebx
	sall %eax
	sall $1, %ebx
	sall $1, %eax
	sall $1, 12(%ebx,%esi,4)
	sall $1, sym
	sall $3, %ebx
	sall $3, %eax
	sall $3, 12(%ebx,%esi,4)
	sall $3, sym
	sall $100, %ebx
	sall $100, %eax
	sall $100, 12(%ebx,%esi,4)
	sall $100, sym
	sall $-100, %ebx
	sall $-100, %eax
	sall $-100, 12(%ebx,%esi,4)
	sall $-100, sym
	sall 12(%ebx,%esi,4)
	sall sym
	shr %bl
	shr %al
	shr %cl
	shr %cl, %bl
	shr %cl, %al
	shr %cl, %cl
	shr %cl, %bx
	shr %cl, %ax
	shr %cl, %dx
	shr %cl, %ebx
	shr %cl, %eax
	shr %bx
	shr %ax
	shr %dx
	shr %ebx
	shr %eax
	shr $1, %bl
	shr $1, %al
	shr $1, %cl
	shr $1, %bx
	shr $1, %ax
	shr $1, %dx
	shr $1, %ebx
	shr $1, %eax
	shr $3, %bl
	shr $3, %al
	shr $3, %cl
	shr $3, %bx
	shr $3, %ax
	shr $3, %dx
	shr $3, %ebx
	shr $3, %eax
	shr $100, %bl
	shr $100, %al
	shr $100, %cl
	shr $100, %bx
	shr $100, %ax
	shr $100, %dx
	shr $100, %ebx
	shr $100, %eax
	shr $-100, %bl
	shr $-100, %al
	shr $-100, %cl
	shr $-100, %bx
	shr $-100, %ax
	shr $-100, %dx
	shr $-100, %ebx
	shr $-100, %eax
	shrb %bl
	shrb %al
	shrb %cl
	shrb %cl, %bl
	shrb %cl, %al
	shrb %cl, %cl
	shrb %cl, 12(%ebx,%esi,4)
	shrb %cl, sym
	shrb $1, %bl
	shrb $1, %al
	shrb $1, %cl
	shrb $1, 12(%ebx,%esi,4)
	shrb $1, sym
	shrb $3, %bl
	shrb $3, %al
	shrb $3, %cl
	shrb $3, 12(%ebx,%esi,4)
	shrb $3, sym
	shrb $100, %bl
	shrb $100, %al
	shrb $100, %cl
	shrb $100, 12(%ebx,%esi,4)
	shrb $100, sym
	shrb $-100, %bl
	shrb $-100, %al
	shrb $-100, %cl
	shrb $-100, 12(%ebx,%esi,4)
	shrb $-100, sym
	shrb 12(%ebx,%esi,4)
	shrb sym
	shrw %cl, %bx
	shrw %cl, %ax
	shrw %cl, %dx
	shrw %cl, 12(%ebx,%esi,4)
	shrw %cl, sym
	shrw %bx
	shrw %ax
	shrw %dx
	shrw $1, %bx
	shrw $1, %ax
	shrw $1, %dx
	shrw $1, 12(%ebx,%esi,4)
	shrw $1, sym
	shrw $3, %bx
	shrw $3, %ax
	shrw $3, %dx
	shrw $3, 12(%ebx,%esi,4)
	shrw $3, sym
	shrw $100, %bx
	shrw $100, %ax
	shrw $100, %dx
	shrw $100, 12(%ebx,%esi,4)
	shrw $100, sym
	shrw $-100, %bx
	shrw $-100, %ax
	shrw $-100, %dx
	shrw $-100, 12(%ebx,%esi,4)
	shrw $-100, sym
	shrw 12(%ebx,%esi,4)
	shrw sym
	shrl %cl, %ebx
	shrl %cl, %eax
	shrl %cl, 12(%ebx,%esi,4)
	shrl %cl, sym
	shrl %ebx
	shrl %eax
	shrl $1, %ebx
	shrl $1, %eax
	shrl $1, 12(%ebx,%esi,4)
	shrl $1, sym
	shrl $3, %ebx
	shrl $3, %eax
	shrl $3, 12(%ebx,%esi,4)
	shrl $3, sym
	shrl $100, %ebx
	shrl $100, %eax
	shrl $100, 12(%ebx,%esi,4)
	shrl $100, sym
	shrl $-100, %ebx
	shrl $-100, %eax
	shrl $-100, 12(%ebx,%esi,4)
	shrl $-100, sym
	shrl 12(%ebx,%esi,4)
	shrl sym
	sar %bl
	sar %al
	sar %cl
	sar %cl, %bl
	sar %cl, %al
	sar %cl, %cl
	sar %cl, %bx
	sar %cl, %ax
	sar %cl, %dx
	sar %cl, %ebx
	sar %cl, %eax
	sar %bx
	sar %ax
	sar %dx
	sar %ebx
	sar %eax
	sar $1, %bl
	sar $1, %al
	sar $1, %cl
	sar $1, %bx
	sar $1, %ax
	sar $1, %dx
	sar $1, %ebx
	sar $1, %eax
	sar $3, %bl
	sar $3, %al
	sar $3, %cl
	sar $3, %bx
	sar $3, %ax
	sar $3, %dx
	sar $3, %ebx
	sar $3, %eax
	sar $100, %bl
	sar $100, %al
	sar $100, %cl
	sar $100, %bx
	sar $100, %ax
	sar $100, %dx
	sar $100, %ebx
	sar $100, %eax
	sar $-100, %bl
	sar $-100, %al
	sar $-100, %cl
	sar $-100, %bx
	sar $-100, %ax
	sar $-100, %dx
	sar $-100, %ebx
	sar $-100, %eax
	sarb %bl
	sarb %al
	sarb %cl
	sarb %cl, %bl
	sarb %cl, %al
	sarb %cl, %cl
	sarb %cl, 12(%ebx,%esi,4)
	sarb %cl, sym
	sarb $1, %bl
	sarb $1, %al
	sarb $1, %cl
	sarb $1, 12(%ebx,%esi,4)
	sarb $1, sym
	sarb $3, %bl
	sarb $3, %al
	sarb $3, %cl
	sarb $3, 12(%ebx,%esi,4)
	sarb $3, sym
	sarb $100, %bl
	sarb $100, %al
	sarb $100, %cl
	sarb $100, 12(%ebx,%esi,4)
	sarb $100, sym
	sarb $-100, %bl
	sarb $-100, %al
	sarb $-100, %cl
	sarb $-100, 12(%ebx,%esi,4)
	sarb $-100, sym
	sarb 12(%ebx,%esi,4)
	sarb sym
	sarw %cl, %bx
	sarw %cl, %ax
	sarw %cl, %dx
	sarw %cl, 12(%ebx,%esi,4)
	sarw %cl, sym
	sarw %bx
	sarw %ax
	sarw %dx
	sarw $1, %bx
	sarw $1, %ax
	sarw $1, %dx
	sarw $1, 12(%ebx,%esi,4)
	sarw $1, sym
	sarw $3, %bx
	sarw $3, %ax
	sarw $3, %dx
	sarw $3, 12(%ebx,%esi,4)
	sarw $3, sym
	sarw $100, %bx
	sarw $100, %ax
	sarw $100, %dx
	sarw $100, 12(%ebx,%esi,4)
	sarw $100, sym
	sarw $-100, %bx
	sarw $-100, %ax
	sarw $-100, %dx
	sarw $-100, 12(%ebx,%esi,4)
	sarw $-100, sym
	sarw 12(%ebx,%esi,4)
	sarw sym
	sarl %cl, %ebx
	sarl %cl, %eax
	sarl %cl, 12(%ebx,%esi,4)
	sarl %cl, sym
	sarl %ebx
	sarl %eax
	sarl $1, %ebx
	sarl $1, %eax
	sarl $1, 12(%ebx,%esi,4)
	sarl $1, sym
	sarl $3, %ebx
	sarl $3, %eax
	sarl $3, 12(%ebx,%esi,4)
	sarl $3, sym
	sarl $100, %ebx
	sarl $100, %eax
	sarl $100, 12(%ebx,%esi,4)
	sarl $100, sym
	sarl $-100, %ebx
	sarl $-100, %eax
	sarl $-100, 12(%ebx,%esi,4)
	sarl $-100, sym
	sarl 12(%ebx,%esi,4)
	sarl sym
	rol %bl
	rol %al
	rol %cl
	rol %cl, %bl
	rol %cl, %al
	rol %cl, %cl
	rol %cl, %bx
	rol %cl, %ax
	rol %cl, %dx
	rol %cl, %ebx
	rol %cl, %eax
	rol %bx
	rol %ax
	rol %dx
	rol %ebx
	rol %eax
	rol $1, %bl
	rol $1, %al
	rol $1, %cl
	rol $1, %bx
	rol $1, %ax
	rol $1, %dx
	rol $1, %ebx
	rol $1, %eax
	rol $3, %bl
	rol $3, %al
	rol $3, %cl
	rol $3, %bx
	rol $3, %ax
	rol $3, %dx
	rol $3, %ebx
	rol $3, %eax
	rol $100, %bl
	rol $100, %al
	rol $100, %cl
	rol $100, %bx
	rol $100, %ax
	rol $100, %dx
	rol $100, %ebx
	rol $100, %eax
	rol $-100, %bl
	rol $-100, %al
	rol $-100, %cl
	rol $-100, %bx
	rol $-100, %ax
	rol $-100, %dx
	rol $-100, %ebx
	rol $-100, %eax
	rolb %bl
	rolb %al
	rolb %cl
	rolb %cl, %bl
	rolb %cl, %al
	rolb %cl, %cl
	rolb %cl, 12(%ebx,%esi,4)
	rolb %cl, sym
	rolb $1, %bl
	rolb $1, %al
	rolb $1, %cl
	rolb $1, 12(%ebx,%esi,4)
	rolb $1, sym
	rolb $3, %bl
	rolb $3, %al
	rolb $3, %cl
	rolb $3, 12(%ebx,%esi,4)
	rolb $3, sym
	rolb $100, %bl
	rolb $100, %al
	rolb $100, %cl
	rolb $100, 12(%ebx,%esi,4)
	rolb $100, sym
	rolb $-100, %bl
	rolb $-100, %al
	rolb $-100, %cl
	rolb $-100, 12(%ebx,%esi,4)
	rolb $-100, sym
	rolb 12(%ebx,%esi,4)
	rolb sym
	rolw %cl, %bx
	rolw %cl, %ax
	rolw %cl, %dx
	rolw %cl, 12(%ebx,%esi,4)
	rolw %cl, sym
	rolw %bx
	rolw %ax
	rolw %dx
	rolw $1, %bx
	rolw $1, %ax
	rolw $1, %dx
	rolw $1, 12(%ebx,%esi,4)
	rolw $1, sym
	rolw $3, %bx
	rolw $3, %ax
	rolw $3, %dx
	rolw $3, 12(%ebx,%esi,4)
	rolw $3, sym
	rolw $100, %bx
	rolw $100, %ax
	rolw $100, %dx
	rolw $100, 12(%ebx,%esi,4)
	rolw $100, sym
	rolw $-100, %bx
	rolw $-100, %ax
	rolw $-100, %dx
	rolw $-100, 12(%ebx,%esi,4)
	rolw $-100, sym
	rolw 12(%ebx,%esi,4)
	rolw sym
	roll %cl, %ebx
	roll %cl, %eax
	roll %cl, 12(%ebx,%esi,4)
	roll %cl, sym
	roll %ebx
	roll %eax
	roll $1, %ebx
	roll $1, %eax
	roll $1, 12(%ebx,%esi,4)
	roll $1, sym
	roll $3, %ebx
	roll $3, %eax
	roll $3, 12(%ebx,%esi,4)
	roll $3, sym
	roll $100, %ebx
	roll $100, %eax
	roll $100, 12(%ebx,%esi,4)
	roll $100, sym
	roll $-100, %ebx
	roll $-100, %eax
	roll $-100, 12(%ebx,%esi,4)
	roll $-100, sym
	roll 12(%ebx,%esi,4)
	roll sym
	ror %bl
	ror %al
	ror %cl
	ror %cl, %bl
	ror %cl, %al
	ror %cl, %cl
	ror %cl, %bx
	ror %cl, %ax
	ror %cl, %dx
	ror %cl, %ebx
	ror %cl, %eax
	ror %bx
	ror %ax
	ror %dx
	ror %ebx
	ror %eax
	ror $1, %bl
	ror $1, %al
	ror $1, %cl
	ror $1, %bx
	ror $1, %ax
	ror $1, %dx
	ror $1, %ebx
	ror $1, %eax
	ror $3, %bl
	ror $3, %al
	ror $3, %cl
	ror $3, %bx
	ror $3, %ax
	ror $3, %dx
	ror $3, %ebx
	ror $3, %eax
	ror $100, %bl
	ror $100, %al
	ror $100, %cl
	ror $100, %bx
	ror $100, %ax
	ror $100, %dx
	ror $100, %ebx
	ror $100, %eax
	ror $-100, %bl
	ror $-100, %al
	ror $-100, %cl
	ror $-100, %bx
	ror $-100, %ax
	ror $-100, %dx
	ror $-100, %ebx
	ror $-100, %eax
	rorb %bl
	rorb %al
	rorb %cl
	rorb %cl, %bl
	rorb %cl, %al
	rorb %cl, %cl
	rorb %cl, 12(%ebx,%esi,4)
	rorb %cl, sym
	rorb $1, %bl
	rorb $1, %al
	rorb $1, %cl
	rorb $1, 12(%ebx,%esi,4)
	rorb $1, sym
	rorb $3, %bl
	rorb $3, %al
	rorb $3, %cl
	rorb $3, 12(%ebx,%esi,4)
	rorb $3, sym
	rorb $100, %bl
	rorb $100, %al
	rorb $100, %cl
	rorb $100, 12(%ebx,%esi,4)
	rorb $100, sym
	rorb $-100, %bl
	rorb $-100, %al
	rorb $-100, %cl
	rorb $-100, 12(%ebx,%esi,4)
	rorb $-100, sym
	rorb 12(%ebx,%esi,4)
	rorb sym
	rorw %cl, %bx
	rorw %cl, %ax
	rorw %cl, %dx
	rorw %cl, 12(%ebx,%esi,4)
	rorw %cl, sym
	rorw %bx
	rorw %ax
	rorw %dx
	rorw $1, %bx
	rorw $1, %ax
	rorw $1, %dx
	rorw $1, 12(%ebx,%esi,4)
	rorw $1, sym
	rorw $3, %bx
	rorw $3, %ax
	rorw $3, %dx
	rorw $3, 12(%ebx,%esi,4)
	rorw $3, sym
	rorw $100, %bx
	rorw $100, %ax
	rorw $100, %dx
	rorw $100, 12(%ebx,%esi,4)
	rorw $100, sym
	rorw $-100, %bx
	rorw $-100, %ax
	rorw $-100, %dx
	rorw $-100, 12(%ebx,%esi,4)
	rorw $-100, sym
	rorw 12(%ebx,%esi,4)
	rorw sym
	rorl %cl, %ebx
	rorl %cl, %eax
	rorl %cl, 12(%ebx,%esi,4)
	rorl %cl, sym
	rorl %ebx
	rorl %eax
	rorl $1, %ebx
	rorl $1, %eax
	rorl $1, 12(%ebx,%esi,4)
	rorl $1, sym
	rorl $3, %ebx
	rorl $3, %eax
	rorl $3, 12(%ebx,%esi,4)
	rorl $3, sym
	rorl $100, %ebx
	rorl $100, %eax
	rorl $100, 12(%ebx,%esi,4)
	rorl $100, sym
	rorl $-100, %ebx
	rorl $-100, %eax
	rorl $-100, 12(%ebx,%esi,4)
	rorl $-100, sym
	rorl 12(%ebx,%esi,4)
	rorl sym
	rcl %bl
	rcl %al
	rcl %cl
	rcl %cl, %bl
	rcl %cl, %al
	rcl %cl, %cl
	rcl %cl, %bx
	rcl %cl, %ax
	rcl %cl, %dx
	rcl %cl, %ebx
	rcl %cl, %eax
	rcl %bx
	rcl %ax
	rcl %dx
	rcl %ebx
	rcl %eax
	rcl $1, %bl
	rcl $1, %al
	rcl $1, %cl
	rcl $1, %bx
	rcl $1, %ax
	rcl $1, %dx
	rcl $1, %ebx
	rcl $1, %eax
	rcl $3, %bl
	rcl $3, %al
	rcl $3, %cl
	rcl $3, %bx
	rcl $3, %ax
	rcl $3, %dx
	rcl $3, %ebx
	rcl $3, %eax
	rcl $100, %bl
	rcl $100, %al
	rcl $100, %cl
	rcl $100, %bx
	rcl $100, %ax
	rcl $100, %dx
	rcl $100, %ebx
	rcl $100, %eax
	rcl $-100, %bl
	rcl $-100, %al
	rcl $-100, %cl
	rcl $-100, %bx
	rcl $-100, %ax
	rcl $-100, %dx
	rcl $-100, %ebx
	rcl $-100, %eax
	rclb %bl
	rclb %al
	rclb %cl
	rclb %cl, %bl
	rclb %cl, %al
	rclb %cl, %cl
	rclb %cl, 12(%ebx,%esi,4)
	rclb %cl, sym
	rclb $1, %bl
	rclb $1, %al
	rclb $1, %cl
	rclb $1, 12(%ebx,%esi,4)
	rclb $1, sym
	rclb $3, %bl
	rclb $3, %al
	rclb $3, %cl
	rclb $3, 12(%ebx,%esi,4)
	rclb $3, sym
	rclb $100, %bl
	rclb $100, %al
	rclb $100, %cl
	rclb $100, 12(%ebx,%esi,4)
	rclb $100, sym
	rclb $-100, %bl
	rclb $-100, %al
	rclb $-100, %cl
	rclb $-100, 12(%ebx,%esi,4)
	rclb $-100, sym
	rclb 12(%ebx,%esi,4)
	rclb sym
	rclw %cl, %bx
	rclw %cl, %ax
	rclw %cl, %dx
	rclw %cl, 12(%ebx,%esi,4)
	rclw %cl, sym
	rclw %bx
	rclw %ax
	rclw %dx
	rclw $1, %bx
	rclw $1, %ax
	rclw $1, %dx
	rclw $1, 12(%ebx,%esi,4)
	rclw $1, sym
	rclw $3, %bx
	rclw $3, %ax
	rclw $3, %dx
	rclw $3, 12(%ebx,%esi,4)
	rclw $3, sym
	rclw $100, %bx
	rclw $100, %ax
	rclw $100, %dx
	rclw $100, 12(%ebx,%esi,4)
	rclw $100, sym
	rclw $-100, %bx
	rclw $-100, %ax
	rclw $-100, %dx
	rclw $-100, 12(%ebx,%esi,4)
	rclw $-100, sym
	rclw 12(%ebx,%esi,4)
	rclw sym
	rcll %cl, %ebx
	rcll %cl, %eax
	rcll %cl, 12(%ebx,%esi,4)
	rcll %cl, sym
	rcll %ebx
	rcll %eax
	rcll $1, %ebx
	rcll $1, %eax
	rcll $1, 12(%ebx,%esi,4)
	rcll $1, sym
	rcll $3, %ebx
	rcll $3, %eax
	rcll $3, 12(%ebx,%esi,4)
	rcll $3, sym
	rcll $100, %ebx
	rcll $100, %eax
	rcll $100, 12(%ebx,%esi,4)
	rcll $100, sym
	rcll $-100, %ebx
	rcll $-100, %eax
	rcll $-100, 12(%ebx,%esi,4)
	rcll $-100, sym
	rcll 12(%ebx,%esi,4)
	rcll sym
	rcr %bl
	rcr %al
	rcr %cl
	rcr %cl, %bl
	rcr %cl, %al
	rcr %cl, %cl
	rcr %cl, %bx
	rcr %cl, %ax
	rcr %cl, %dx
	rcr %cl, %ebx
	rcr %cl, %eax
	rcr %bx
	rcr %ax
	rcr %dx
	rcr %ebx
	rcr %eax
	rcr $1, %bl
	rcr $1, %al
	rcr $1, %cl
	rcr $1, %bx
	rcr $1, %ax
	rcr $1, %dx
	rcr $1, %ebx
	rcr $1, %eax
	rcr $3, %bl
	rcr $3, %al
	rcr $3, %cl
	rcr $3, %bx
	rcr $3, %ax
	rcr $3, %dx
	rcr $3, %ebx
	rcr $3, %eax
	rcr $100, %bl
	rcr $100, %al
	rcr $100, %cl
	rcr $100, %bx
	rcr $100, %ax
	rcr $100, %dx
	rcr $100, %ebx
	rcr $100, %eax
	rcr $-100, %bl
	rcr $-100, %al
	rcr $-100, %cl
	rcr $-100, %bx
	rcr $-100, %ax
	rcr $-100, %dx
	rcr $-100, %ebx
	rcr $-100, %eax
	rcrb %bl
	rcrb %al
	rcrb %cl
	rcrb %cl, %bl
	rcrb %cl, %al
	rcrb %cl, %cl
	rcrb %cl, 12(%ebx,%esi,4)
	rcrb %cl, sym
	rcrb $1, %bl
	rcrb $1, %al
	rcrb $1, %cl
	rcrb $1, 12(%ebx,%esi,4)
	rcrb $1, sym
	rcrb $3, %bl
	rcrb $3, %al
	rcrb $3, %cl
	rcrb $3, 12(%ebx,%esi,4)
	rcrb $3, sym
	rcrb $100, %bl
	rcrb $100, %al
	rcrb $100, %cl
	rcrb $100, 12(%ebx,%esi,4)
	rcrb $100, sym
	rcrb $-100, %bl
	rcrb $-100, %al
	rcrb $-100, %cl
	rcrb $-100, 12(%ebx,%esi,4)
	rcrb $-100, sym
	rcrb 12(%ebx,%esi,4)
	rcrb sym
	rcrw %cl, %bx
	rcrw %cl, %ax
	rcrw %cl, %dx
	rcrw %cl, 12(%ebx,%esi,4)
	rcrw %cl, sym
	rcrw %bx
	rcrw %ax
	rcrw %dx
	rcrw $1, %bx
	rcrw $1, %ax
	rcrw $1, %dx
	rcrw $1, 12(%ebx,%esi,4)
	rcrw $1, sym
	rcrw $3, %bx
	rcrw $3, %ax
	rcrw $3, %dx
	rcrw $3, 12(%ebx,%esi,4)
	rcrw $3, sym
	rcrw $100, %bx
	rcrw $100, %ax
	rcrw $100, %dx
	rcrw $100, 12(%ebx,%esi,4)
	rcrw $100, sym
	rcrw $-100, %bx
	rcrw $-100, %ax
	rcrw $-100, %dx
	rcrw $-100, 12(%ebx,%esi,4)
	rcrw $-100, sym
	rcrw 12(%ebx,%esi,4)
	rcrw sym
	rcrl %cl, %ebx
	rcrl %cl, %eax
	rcrl %cl, 12(%ebx,%esi,4)
	rcrl %cl, sym
	rcrl %ebx
	rcrl %eax
	rcrl $1, %ebx
	rcrl $1, %eax
	rcrl $1, 12(%ebx,%esi,4)
	rcrl $1, sym
	rcrl $3, %ebx
	rcrl $3, %eax
	rcrl $3, 12(%ebx,%esi,4)
	rcrl $3, sym
	rcrl $100, %ebx
	rcrl $100, %eax
	rcrl $100, 12(%ebx,%esi,4)
	rcrl $100, sym
	rcrl $-100, %ebx
	rcrl $-100, %eax
	rcrl $-100, 12(%ebx,%esi,4)
	rcrl $-100, sym
	rcrl 12(%ebx,%esi,4)
	rcrl sym
	shld %bx, %bx
	shld %bx, %ax
	shld %bx, %dx
	shld %bx, 12(%ebx,%esi,4)
	shld %bx, sym
	shld %ax, %bx
	shld %ax, %ax
	shld %ax, %dx
	shld %ax, 12(%ebx,%esi,4)
	shld %ax, sym
	shld %dx, %bx
	shld %dx, %ax
	shld %dx, %dx
	shld %dx, 12(%ebx,%esi,4)
	shld %dx, sym
	shld %ebx, %ebx
	shld %ebx, %eax
	shld %ebx, 12(%ebx,%esi,4)
	shld %ebx, sym
	shld %eax, %ebx
	shld %eax, %eax
	shld %eax, 12(%ebx,%esi,4)
	shld %eax, sym
	shldw %bx, %bx
	shldw %bx, %ax
	shldw %bx, %dx
	shldw %bx, 12(%ebx,%esi,4)
	shldw %bx, sym
	shldw %ax, %bx
	shldw %ax, %ax
	shldw %ax, %dx
	shldw %ax, 12(%ebx,%esi,4)
	shldw %ax, sym
	shldw %dx, %bx
	shldw %dx, %ax
	shldw %dx, %dx
	shldw %dx, 12(%ebx,%esi,4)
	shldw %dx, sym
	shldl %ebx, %ebx
	shldl %ebx, %eax
	shldl %ebx, 12(%ebx,%esi,4)
	shldl %ebx, sym
	shldl %eax, %ebx
	shldl %eax, %eax
	shldl %eax, 12(%ebx,%esi,4)
	shldl %eax, sym
	shrd %bx, %bx
	shrd %bx, %ax
	shrd %bx, %dx
	shrd %bx, 12(%ebx,%esi,4)
	shrd %bx, sym
	shrd %ax, %bx
	shrd %ax, %ax
	shrd %ax, %dx
	shrd %ax, 12(%ebx,%esi,4)
	shrd %ax, sym
	shrd %dx, %bx
	shrd %dx, %ax
	shrd %dx, %dx
	shrd %dx, 12(%ebx,%esi,4)
	shrd %dx, sym
	shrd %ebx, %ebx
	shrd %ebx, %eax
	shrd %ebx, 12(%ebx,%esi,4)
	shrd %ebx, sym
	shrd %eax, %ebx
	shrd %eax, %eax
	shrd %eax, 12(%ebx,%esi,4)
	shrd %eax, sym
	shrdw %bx, %bx
	shrdw %bx, %ax
	shrdw %bx, %dx
	shrdw %bx, 12(%ebx,%esi,4)
	shrdw %bx, sym
	shrdw %ax, %bx
	shrdw %ax, %ax
	shrdw %ax, %dx
	shrdw %ax, 12(%ebx,%esi,4)
	shrdw %ax, sym
	shrdw %dx, %bx
	shrdw %dx, %ax
	shrdw %dx, %dx
	shrdw %dx, 12(%ebx,%esi,4)
	shrdw %dx, sym
	shrdl %ebx, %ebx
	shrdl %ebx, %eax
	shrdl %ebx, 12(%ebx,%esi,4)
	shrdl %ebx, sym
	shrdl %eax, %ebx
	shrdl %eax, %eax
	shrdl %eax, 12(%ebx,%esi,4)
	shrdl %eax, sym
	bt %bx, %bx
	bt %bx, %ax
	bt %bx, %dx
	bt %bx, 12(%ebx,%esi,4)
	bt %bx, sym
	bt %ax, %bx
	bt %ax, %ax
	bt %ax, %dx
	bt %ax, 12(%ebx,%esi,4)
	bt %ax, sym
	bt %dx, %bx
	bt %dx, %ax
	bt %dx, %dx
	bt %dx, 12(%ebx,%esi,4)
	bt %dx, sym
	bt %ebx, %ebx
	bt %ebx, %eax
	bt %ebx, 12(%ebx,%esi,4)
	bt %ebx, sym
	bt %eax, %ebx
	bt %eax, %eax
	bt %eax, 12(%ebx,%esi,4)
	bt %eax, sym
	bt $1, %bx
	bt $1, %ax
	bt $1, %dx
	bt $1, %ebx
	bt $1, %eax
	bt $3, %bx
	bt $3, %ax
	bt $3, %dx
	bt $3, %ebx
	bt $3, %eax
	bt $100, %bx
	bt $100, %ax
	bt $100, %dx
	bt $100, %ebx
	bt $100, %eax
	bt $-100, %bx
	bt $-100, %ax
	bt $-100, %dx
	bt $-100, %ebx
	bt $-100, %eax
	btw %bx, %bx
	btw %bx, %ax
	btw %bx, %dx
	btw %bx, 12(%ebx,%esi,4)
	btw %bx, sym
	btw %ax, %bx
	btw %ax, %ax
	btw %ax, %dx
	btw %ax, 12(%ebx,%esi,4)
	btw %ax, sym
	btw %dx, %bx
	btw %dx, %ax
	btw %dx, %dx
	btw %dx, 12(%ebx,%esi,4)
	btw %dx, sym
	btw $1, %bx
	btw $1, %ax
	btw $1, %dx
	btw $1, 12(%ebx,%esi,4)
	btw $1, sym
	btw $3, %bx
	btw $3, %ax
	btw $3, %dx
	btw $3, 12(%ebx,%esi,4)
	btw $3, sym
	btw $100, %bx
	btw $100, %ax
	btw $100, %dx
	btw $100, 12(%ebx,%esi,4)
	btw $100, sym
	btw $-100, %bx
	btw $-100, %ax
	btw $-100, %dx
	btw $-100, 12(%ebx,%esi,4)
	btw $-100, sym
	btl %ebx, %ebx
	btl %ebx, %eax
	btl %ebx, 12(%ebx,%esi,4)
	btl %ebx, sym
	btl %eax, %ebx
	btl %eax, %eax
	btl %eax, 12(%ebx,%esi,4)
	btl %eax, sym
	btl $1, %ebx
	btl $1, %eax
	btl $1, 12(%ebx,%esi,4)
	btl $1, sym
	btl $3, %ebx
	btl $3, %eax
	btl $3, 12(%ebx,%esi,4)
	btl $3, sym
	btl $100, %ebx
	btl $100, %eax
	btl $100, 12(%ebx,%esi,4)
	btl $100, sym
	btl $-100, %ebx
	btl $-100, %eax
	btl $-100, 12(%ebx,%esi,4)
	btl $-100, sym
	bts %bx, %bx
	bts %bx, %ax
	bts %bx, %dx
	bts %bx, 12(%ebx,%esi,4)
	bts %bx, sym
	bts %ax, %bx
	bts %ax, %ax
	bts %ax, %dx
	bts %ax, 12(%ebx,%esi,4)
	bts %ax, sym
	bts %dx, %bx
	bts %dx, %ax
	bts %dx, %dx
	bts %dx, 12(%ebx,%esi,4)
	bts %dx, sym
	bts %ebx, %ebx
	bts %ebx, %eax
	bts %ebx, 12(%ebx,%esi,4)
	bts %ebx, sym
	bts %eax, %ebx
	bts %eax, %eax
	bts %eax, 12(%ebx,%esi,4)
	bts %eax, sym
	bts $1, %bx
	bts $1, %ax
	bts $1, %dx
	bts $1, %ebx
	bts $1, %eax
	bts $3, %bx
	bts $3, %ax
	bts $3, %dx
	bts $3, %ebx
	bts $3, %eax
	bts $100, %bx
	bts $100, %ax
	bts $100, %dx
	bts $100, %ebx
	bts $100, %eax
	bts $-100, %bx
	bts $-100, %ax
	bts $-100, %dx
	bts $-100, %ebx
	bts $-100, %eax
	btsw %bx, %bx
	btsw %bx, %ax
	btsw %bx, %dx
	btsw %bx, 12(%ebx,%esi,4)
	btsw %bx, sym
	btsw %ax, %bx
	btsw %ax, %ax
	btsw %ax, %dx
	btsw %ax, 12(%ebx,%esi,4)
	btsw %ax, sym
	btsw %dx, %bx
	btsw %dx, %ax
	btsw %dx, %dx
	btsw %dx, 12(%ebx,%esi,4)
	btsw %dx, sym
	btsw $1, %bx
	btsw $1, %ax
	btsw $1, %dx
	btsw $1, 12(%ebx,%esi,4)
	btsw $1, sym
	btsw $3, %bx
	btsw $3, %ax
	btsw $3, %dx
	btsw $3, 12(%ebx,%esi,4)
	btsw $3, sym
	btsw $100, %bx
	btsw $100, %ax
	btsw $100, %dx
	btsw $100, 12(%ebx,%esi,4)
	btsw $100, sym
	btsw $-100, %bx
	btsw $-100, %ax
	btsw $-100, %dx
	btsw $-100, 12(%ebx,%esi,4)
	btsw $-100, sym
	btsl %ebx, %ebx
	btsl %ebx, %eax
	btsl %ebx, 12(%ebx,%esi,4)
	btsl %ebx, sym
	btsl %eax, %ebx
	btsl %eax, %eax
	btsl %eax, 12(%ebx,%esi,4)
	btsl %eax, sym
	btsl $1, %ebx
	btsl $1, %eax
	btsl $1, 12(%ebx,%esi,4)
	btsl $1, sym
	btsl $3, %ebx
	btsl $3, %eax
	btsl $3, 12(%ebx,%esi,4)
	btsl $3, sym
	btsl $100, %ebx
	btsl $100, %eax
	btsl $100, 12(%ebx,%esi,4)
	btsl $100, sym
	btsl $-100, %ebx
	btsl $-100, %eax
	btsl $-100, 12(%ebx,%esi,4)
	btsl $-100, sym
	btr %bx, %bx
	btr %bx, %ax
	btr %bx, %dx
	btr %bx, 12(%ebx,%esi,4)
	btr %bx, sym
	btr %ax, %bx
	btr %ax, %ax
	btr %ax, %dx
	btr %ax, 12(%ebx,%esi,4)
	btr %ax, sym
	btr %dx, %bx
	btr %dx, %ax
	btr %dx, %dx
	btr %dx, 12(%ebx,%esi,4)
	btr %dx, sym
	btr %ebx, %ebx
	btr %ebx, %eax
	btr %ebx, 12(%ebx,%esi,4)
	btr %ebx, sym
	btr %eax, %ebx
	btr %eax, %eax
	btr %eax, 12(%ebx,%esi,4)
	btr %eax, sym
	btr $1, %bx
	btr $1, %ax
	btr $1, %dx
	btr $1, %ebx
	btr $1, %eax
	btr $3, %bx
	btr $3, %ax
	btr $3, %dx
	btr $3, %ebx
	btr $3, %eax
	btr $100, %bx
	btr $100, %ax
	btr $100, %dx
	btr $100, %ebx
	btr $100, %eax
	btr $-100, %bx
	btr $-100, %ax
	btr $-100, %dx
	btr $-100, %ebx
	btr $-100, %eax
	btrw %bx, %bx
	btrw %bx, %ax
	btrw %bx, %dx
	btrw %bx, 12(%ebx,%esi,4)
	btrw %bx, sym
	btrw %ax, %bx
	btrw %ax, %ax
	btrw %ax, %dx
	btrw %ax, 12(%ebx,%esi,4)
	btrw %ax, sym
	btrw %dx, %bx
	btrw %dx, %ax
	btrw %dx, %dx
	btrw %dx, 12(%ebx,%esi,4)
	btrw %dx, sym
	btrw $1, %bx
	btrw $1, %ax
	btrw $1, %dx
	btrw $1, 12(%ebx,%esi,4)
	btrw $1, sym
	btrw $3, %bx
	btrw $3, %ax
	btrw $3, %dx
	btrw $3, 12(%ebx,%esi,4)
	btrw $3, sym
	btrw $100, %bx
	btrw $100, %ax
	btrw $100, %dx
	btrw $100, 12(%ebx,%esi,4)
	btrw $100, sym
	btrw $-100, %bx
	btrw $-100, %ax
	btrw $-100, %dx
	btrw $-100, 12(%ebx,%esi,4)
	btrw $-100, sym
	btrl %ebx, %ebx
	btrl %ebx, %eax
	btrl %ebx, 12(%ebx,%esi,4)
	btrl %ebx, sym
	btrl %eax, %ebx
	btrl %eax, %eax
	btrl %eax, 12(%ebx,%esi,4)
	btrl %eax, sym
	btrl $1, %ebx
	btrl $1, %eax
	btrl $1, 12(%ebx,%esi,4)
	btrl $1, sym
	btrl $3, %ebx
	btrl $3, %eax
	btrl $3, 12(%ebx,%esi,4)
	btrl $3, sym
	btrl $100, %ebx
	btrl $100, %eax
	btrl $100, 12(%ebx,%esi,4)
	btrl $100, sym
	btrl $-100, %ebx
	btrl $-100, %eax
	btrl $-100, 12(%ebx,%esi,4)
	btrl $-100, sym
	btc %bx, %bx
	btc %bx, %ax
	btc %bx, %dx
	btc %bx, 12(%ebx,%esi,4)
	btc %bx, sym
	btc %ax, %bx
	btc %ax, %ax
	btc %ax, %dx
	btc %ax, 12(%ebx,%esi,4)
	btc %ax, sym
	btc %dx, %bx
	btc %dx, %ax
	btc %dx, %dx
	btc %dx, 12(%ebx,%esi,4)
	btc %dx, sym
	btc %ebx, %ebx
	btc %ebx, %eax
	btc %ebx, 12(%ebx,%esi,4)
	btc %ebx, sym
	btc %eax, %ebx
	btc %eax, %eax
	btc %eax, 12(%ebx,%esi,4)
	btc %eax, sym
	btc $1, %bx
	btc $1, %ax
	btc $1, %dx
	btc $1, %ebx
	btc $1, %eax
	btc $3, %bx
	btc $3, %ax
	btc $3, %dx
	btc $3, %ebx
	btc $3, %eax
	btc $100, %bx
	btc $100, %ax
	btc $100, %dx
	btc $100, %ebx
	btc $100, %eax
	btc $-100, %bx
	btc $-100, %ax
	btc $-100, %dx
	btc $-100, %ebx
	btc $-100, %eax
	btcw %bx, %bx
	btcw %bx, %ax
	btcw %bx, %dx
	btcw %bx, 12(%ebx,%esi,4)
	btcw %bx, sym
	btcw %ax, %bx
	btcw %ax, %ax
	btcw %ax, %dx
	btcw %ax, 12(%ebx,%esi,4)
	btcw %ax, sym
	btcw %dx, %bx
	btcw %dx, %ax
	btcw %dx, %dx
	btcw %dx, 12(%ebx,%esi,4)
	btcw %dx, sym
	btcw $1, %bx
	btcw $1, %ax
	btcw $1, %dx
	btcw $1, 12(%ebx,%esi,4)
	btcw $1, sym
	btcw $3, %bx
	btcw $3, %ax
	btcw $3, %dx
	btcw $3, 12(%ebx,%esi,4)
	btcw $3, sym
	btcw $100, %bx
	btcw $100, %ax
	btcw $100, %dx
	btcw $100, 12(%ebx,%esi,4)
	btcw $100, sym
	btcw $-100, %bx
	btcw $-100, %ax
	btcw $-100, %dx
	btcw $-100, 12(%ebx,%esi,4)
	btcw $-100, sym
	btcl %ebx, %ebx
	btcl %ebx, %eax
	btcl %ebx, 12(%ebx,%esi,4)
	btcl %ebx, sym
	btcl %eax, %ebx
	btcl %eax, %eax
	btcl %eax, 12(%ebx,%esi,4)
	btcl %eax, sym
	btcl $1, %ebx
	btcl $1, %eax
	btcl $1, 12(%ebx,%esi,4)
	btcl $1, sym
	btcl $3, %ebx
	btcl $3, %eax
	btcl $3, 12(%ebx,%esi,4)
	btcl $3, sym
	btcl $100, %ebx
	btcl $100, %eax
	btcl $100, 12(%ebx,%esi,4)
	btcl $100, sym
	btcl $-100, %ebx
	btcl $-100, %eax
	btcl $-100, 12(%ebx,%esi,4)
	btcl $-100, sym
	bsf %bx, %bx
	bsf %bx, %ax
	bsf %bx, %dx
	bsf %ax, %bx
	bsf %ax, %ax
	bsf %ax, %dx
	bsf %dx, %bx
	bsf %dx, %ax
	bsf %dx, %dx
	bsf %ebx, %ebx
	bsf %ebx, %eax
	bsf %eax, %ebx
	bsf %eax, %eax
	bsf 12(%ebx,%esi,4), %bx
	bsf 12(%ebx,%esi,4), %ax
	bsf 12(%ebx,%esi,4), %dx
	bsf 12(%ebx,%esi,4), %ebx
	bsf 12(%ebx,%esi,4), %eax
	bsf sym, %bx
	bsf sym, %ax
	bsf sym, %dx
	bsf sym, %ebx
	bsf sym, %eax
	bsfw %bx, %bx
	bsfw %bx, %ax
	bsfw %bx, %dx
	bsfw %ax, %bx
	bsfw %ax, %ax
	bsfw %ax, %dx
	bsfw %dx, %bx
	bsfw %dx, %ax
	bsfw %dx, %dx
	bsfw 12(%ebx,%esi,4), %bx
	bsfw 12(%ebx,%esi,4), %ax
	bsfw 12(%ebx,%esi,4), %dx
	bsfw sym, %bx
	bsfw sym, %ax
	bsfw sym, %dx
	bsfl %ebx, %ebx
	bsfl %ebx, %eax
	bsfl %eax, %ebx
	bsfl %eax, %eax
	bsfl 12(%ebx,%esi,4), %ebx
	bsfl 12(%ebx,%esi,4), %eax
	bsfl sym, %ebx
	bsfl sym, %eax
	bsr %bx, %bx
	bsr %bx, %ax
	bsr %bx, %dx
	bsr %ax, %bx
	bsr %ax, %ax
	bsr %ax, %dx
	bsr %dx, %bx
	bsr %dx, %ax
	bsr %dx, %dx
	bsr %ebx, %ebx
	bsr %ebx, %eax
	bsr %eax, %ebx
	bsr %eax, %eax
	bsr 12(%ebx,%esi,4), %bx
	bsr 12(%ebx,%esi,4), %ax
	bsr 12(%ebx,%esi,4), %dx
	bsr 12(%ebx,%esi,4), %ebx
	bsr 12(%ebx,%esi,4), %eax
	bsr sym, %bx
	bsr sym, %ax
	bsr sym, %dx
	bsr sym, %ebx
	bsr sym, %eax
	bsrw %bx, %bx
	bsrw %bx, %ax
	bsrw %bx, %dx
	bsrw %ax, %bx
	bsrw %ax, %ax
	bsrw %ax, %dx
	bsrw %dx, %bx
	bsrw %dx, %ax
	bsrw %dx, %dx
	bsrw 12(%ebx,%esi,4), %bx
	bsrw 12(%ebx,%esi,4), %ax
	bsrw 12(%ebx,%esi,4), %dx
	bsrw sym, %bx
	bsrw sym, %ax
	bsrw sym, %dx
	bsrl %ebx, %ebx
	bsrl %ebx, %eax
	bsrl %eax, %ebx
	bsrl %eax, %eax
	bsrl 12(%ebx,%esi,4), %ebx
	bsrl 12(%ebx,%esi,4), %eax
	bsrl sym, %ebx
	bsrl sym, %eax
	xadd %bl, %bl
	xadd %bl, %al
	xadd %bl, %cl
	xadd %bl, 12(%ebx,%esi,4)
	xadd %bl, sym
	xadd %al, %bl
	xadd %al, %al
	xadd %al, %cl
	xadd %al, 12(%ebx,%esi,4)
	xadd %al, sym
	xadd %cl, %bl
	xadd %cl, %al
	xadd %cl, %cl
	xadd %cl, 12(%ebx,%esi,4)
	xadd %cl, sym
	xadd %bx, %bx
	xadd %bx, %ax
	xadd %bx, %dx
	xadd %bx, 12(%ebx,%esi,4)
	xadd %bx, sym
	xadd %ax, %bx
	xadd %ax, %ax
	xadd %ax, %dx
	xadd %ax, 12(%ebx,%esi,4)
	xadd %ax, sym
	xadd %dx, %bx
	xadd %dx, %ax
	xadd %dx, %dx
	xadd %dx, 12(%ebx,%esi,4)
	xadd %dx, sym
	xadd %ebx, %ebx
	xadd %ebx, %eax
	xadd %ebx, 12(%ebx,%esi,4)
	xadd %ebx, sym
	xadd %eax, %ebx
	xadd %eax, %eax
	xadd %eax, 12(%ebx,%esi,4)
	xadd %eax, sym
	xaddb %bl, %bl
	xaddb %bl, %al
	xaddb %bl, %cl
	xaddb %bl, 12(%ebx,%esi,4)
	xaddb %bl, sym
	xaddb %al, %bl
	xaddb %al, %al
	xaddb %al, %cl
	xaddb %al, 12(%ebx,%esi,4)
	xaddb %al, sym
	xaddb %cl, %bl
	xaddb %cl, %al
	xaddb %cl, %cl
	xaddb %cl, 12(%ebx,%esi,4)
	xaddb %cl, sym
	xaddw %bx, %bx
	xaddw %bx, %ax
	xaddw %bx, %dx
	xaddw %bx, 12(%ebx,%esi,4)
	xaddw %bx, sym
	xaddw %ax, %bx
	xaddw %ax, %ax
	xaddw %ax, %dx
	xaddw %ax, 12(%ebx,%esi,4)
	xaddw %ax, sym
	xaddw %dx, %bx
	xaddw %dx, %ax
	xaddw %dx, %dx
	xaddw %dx, 12(%ebx,%esi,4)
	xaddw %dx, sym
	xaddl %ebx, %ebx
	xaddl %ebx, %eax
	xaddl %ebx, 12(%ebx,%esi,4)
	xaddl %ebx, sym
	xaddl %eax, %ebx
	xaddl %eax, %eax
	xaddl %eax, 12(%ebx,%esi,4)
	xaddl %eax, sym
	cmpxchg %bl, %bl
	cmpxchg %bl, %al
	cmpxchg %bl, %cl
	cmpxchg %bl, 12(%ebx,%esi,4)
	cmpxchg %bl, sym
	cmpxchg %al, %bl
	cmpxchg %al, %al
	cmpxchg %al, %cl
	cmpxchg %al, 12(%ebx,%esi,4)
	cmpxchg %al, sym
	cmpxchg %cl, %bl
	cmpxchg %cl, %al
	cmpxchg %cl, %cl
	cmpxchg %cl, 12(%ebx,%esi,4)
	cmpxchg %cl, sym
	cmpxchg %bx, %bx
	cmpxchg %bx, %ax
	cmpxchg %bx, %dx
	cmpxchg %bx, 12(%ebx,%esi,4)
	cmpxchg %bx, sym
	cmpxchg %ax, %bx
	cmpxchg %ax, %ax
	cmpxchg %ax, %dx
	cmpxchg %ax, 12(%ebx,%esi,4)
	cmpxchg %ax, sym
	cmpxchg %dx, %bx
	cmpxchg %dx, %ax
	cmpxchg %dx, %dx
	cmpxchg %dx, 12(%ebx,%esi,4)
	cmpxchg %dx, sym
	cmpxchg %ebx, %ebx
	cmpxchg %ebx, %eax
	cmpxchg %ebx, 12(%ebx,%esi,4)
	cmpxchg %ebx, sym
	cmpxchg %eax, %ebx
	cmpxchg %eax, %eax
	cmpxchg %eax, 12(%ebx,%esi,4)
	cmpxchg %eax, sym
	cmpxchgb %bl, %bl
	cmpxchgb %bl, %al
	cmpxchgb %bl, %cl
	cmpxchgb %bl, 12(%ebx,%esi,4)
	cmpxchgb %bl, sym
	cmpxchgb %al, %bl
	cmpxchgb %al, %al
	cmpxchgb %al, %cl
	cmpxchgb %al, 12(%ebx,%esi,4)
	cmpxchgb %al, sym
	cmpxchgb %cl, %bl
	cmpxchgb %cl, %al
	cmpxchgb %cl, %cl
	cmpxchgb %cl, 12(%ebx,%esi,4)
	cmpxchgb %cl, sym
	cmpxchgw %bx, %bx
	cmpxchgw %bx, %ax
	cmpxchgw %bx, %dx
	cmpxchgw %bx, 12(%ebx,%esi,4)
	cmpxchgw %bx, sym
	cmpxchgw %ax, %bx
	cmpxchgw %ax, %ax
	cmpxchgw %ax, %dx
	cmpxchgw %ax, 12(%ebx,%esi,4)
	cmpxchgw %ax, sym
	cmpxchgw %dx, %bx
	cmpxchgw %dx, %ax
	cmpxchgw %dx, %dx
	cmpxchgw %dx, 12(%ebx,%esi,4)
	cmpxchgw %dx, sym
	cmpxchgl %ebx, %ebx
	cmpxchgl %ebx, %eax
	cmpxchgl %ebx, 12(%ebx,%esi,4)
	cmpxchgl %ebx, sym
	cmpxchgl %eax, %ebx
	cmpxchgl %eax, %eax
	cmpxchgl %eax, 12(%ebx,%esi,4)
	cmpxchgl %eax, sym
	in %dx, %al
	in %dx, %ax
	in %dx, %eax
	in $1, %al
	in $1, %ax
	in $1, %eax
	in $3, %al
	in $3, %ax
	in $3, %eax
	in $100, %al
	in $100, %ax
	in $100, %eax
	in $-100, %al
	in $-100, %ax
	in $-100, %eax
	inb %dx
	inb %dx, %al
	inb $1
	inb $1, %al
	inb $3
	inb $3, %al
	inb $100
	inb $100, %al
	inb $-100
	inb $-100, %al
	inw %dx
	inw %dx, %ax
	inw $1
	inw $1, %ax
	inw $3
	inw $3, %ax
	inw $100
	inw $100, %ax
	inw $-100
	inw $-100, %ax
	inl %dx
	inl %dx, %eax
	inl $1
	inl $1, %eax
	inl $3
	inl $3, %eax
	inl $100
	inl $100, %eax
	inl $-100
	inl $-100, %eax
	out %al, %dx
	out %al, $1
	out %al, $3
	out %al, $100
	out %al, $-100
	out %ax, %dx
	out %ax, $1
	out %ax, $3
	out %ax, $100
	out %ax, $-100
	out %eax, %dx
	out %eax, $1
	out %eax, $3
	out %eax, $100
	out %eax, $-100
	outb %al, %dx
	outb %al, $1
	outb %al, $3
	outb %al, $100
	outb %al, $-100
	outb %dx
	outb $1
	outb $3
	outb $100
	outb $-100
	outw %ax, %dx
	outw %ax, $1
	outw %ax, $3
	outw %ax, $100
	outw %ax, $-100
	outw %dx
	outw $1
	outw $3
	outw $100
	outw $-100
	outl %dx
	outl %eax, %dx
	outl %eax, $1
	outl %eax, $3
	outl %eax, $100
	outl %eax, $-100
	outl $1
	outl $3
	outl $100
	outl $-100
	push %bx
	push %ax
	push %dx
	push %ebx
	push %eax
	push $1
	push $3
	push $100
	push $-100
	push $1000
	push $100000
	push $sym
	push 12(%ebx,%esi,4)
	push sym
	pushw %bx
	pushw %ax
	pushw %dx
	pushw $1
	pushw $3
	pushw $100
	pushw $-100
	pushw $1000
	pushw 12(%ebx,%esi,4)
	pushw sym
	pushl %ebx
	pushl %eax
	pushl $1
	pushl $3
	pushl $100
	pushl $-100
	pushl $1000
	pushl $100000
	pushl $sym
	pushl 12(%ebx,%esi,4)
	pushl sym
	pop %bx
	pop %ax
	pop %dx
	pop %ebx
	pop %eax
	pop 12(%ebx,%esi,4)
	pop sym
	popw %bx
	popw %ax
	popw %dx
	popw 12(%ebx,%esi,4)
	popw sym
	popl %ebx
	popl %eax
	popl 12(%ebx,%esi,4)
	popl sym
	inc %bl
	inc %al
	inc %cl
	inc %bx
	inc %ax
	inc %dx
	inc %ebx
	inc %eax
	incb %bl
	incb %al
	incb %cl
	incb 12(%ebx,%esi,4)
	incb sym
	incw %bx
	incw %ax
	incw %dx
	incw 12(%ebx,%esi,4)
	incw sym
	incl %ebx
	incl %eax
	incl 12(%ebx,%esi,4)
	incl sym
	dec %bl
	dec %al
	dec %cl
	dec %bx
	dec %ax
	dec %dx
	dec %ebx
	dec %eax
	decb %bl
	decb %al
	decb %cl
	decb 12(%ebx,%esi,4)
	decb sym
	decw %bx
	decw %ax
	decw %dx
	decw 12(%ebx,%esi,4)
	decw sym
	decl %ebx
	decl %eax
	decl 12(%ebx,%esi,4)
	decl sym
	neg %bl
	neg %al
	neg %cl
	neg %bx
	neg %ax
	neg %dx
	neg %ebx
	neg %eax
	negb %bl
	negb %al
	negb %cl
	negb 12(%ebx,%esi,4)
	negb sym
	negw %bx
	negw %ax
	negw %dx
	negw 12(%ebx,%esi,4)
	negw sym
	negl %ebx
	negl %eax
	negl 12(%ebx,%esi,4)
	negl sym
	not %bl
	not %al
	not %cl
	not %bx
	not %ax
	not %dx
	not %ebx
	not %eax
	notb %bl
	notb %al
	notb %cl
	notb 12(%ebx,%esi,4)
	notb sym
	notw %bx
	notw %ax
	notw %dx
	notw 12(%ebx,%esi,4)
	notw sym
	notl %ebx
	notl %eax
	notl 12(%ebx,%esi,4)
	notl sym
	mul %bl
	mul %al
	mul %cl
	mul %bx
	mul %ax
	mul %dx
	mul %ebx
	mul %eax
	mulb %bl
	mulb %al
	mulb %cl
	mulb 12(%ebx,%esi,4)
	mulb sym
	mulw %bx
	mulw %ax
	mulw %dx
	mulw 12(%ebx,%esi,4)
	mulw sym
	mull %ebx
	mull %eax
	mull 12(%ebx,%esi,4)
	mull sym
	div %bl
	div %bl, %al
	div %al
	div %al, %al
	div %cl
	div %cl, %al
	div %bx
	div %bx, %ax
	div %ax
	div %ax, %ax
	div %dx
	div %dx, %ax
	div %ebx
	div %ebx, %eax
	div %eax
	div %eax, %eax
	div 12(%ebx,%esi,4), %al
	div 12(%ebx,%esi,4), %ax
	div 12(%ebx,%esi,4), %eax
	div sym, %al
	div sym, %ax
	div sym, %eax
	divb %bl
	divb %bl, %al
	divb %al
	divb %al, %al
	divb %cl
	divb %cl, %al
	divb 12(%ebx,%esi,4)
	divb 12(%ebx,%esi,4), %al
	divb sym
	divb sym, %al
	divw %bx
	divw %bx, %ax
	divw %ax
	divw %ax, %ax
	divw %dx
	divw %dx, %ax
	divw 12(%ebx,%esi,4)
	divw 12(%ebx,%esi,4), %ax
	divw sym
	divw sym, %ax
	divl %ebx
	divl %ebx, %eax
	divl %eax
	divl %eax, %eax
	divl 12(%ebx,%esi,4)
	divl 12(%ebx,%esi,4), %eax
	divl sym
	divl sym, %eax
	idiv %bl
	idiv %bl, %al
	idiv %al
	idiv %al, %al
	idiv %cl
	idiv %cl, %al
	idiv %bx
	idiv %bx, %ax
	idiv %ax
	idiv %ax, %ax
	idiv %dx
	idiv %dx, %ax
	idiv %ebx
	idiv %ebx, %eax
	idiv %eax
	idiv %eax, %eax
	idiv 12(%ebx,%esi,4), %al
	idiv 12(%ebx,%esi,4), %ax
	idiv 12(%ebx,%esi,4), %eax
	idiv sym, %al
	idiv sym, %ax
	idiv sym, %eax
	idivb %bl
	idivb %bl, %al
	idivb %al
	idivb %al, %al
	idivb %cl
	idivb %cl, %al
	idivb 12(%ebx,%esi,4)
	idivb 12(%ebx,%esi,4), %al
	idivb sym
	idivb sym, %al
	idivw %bx
	idivw %bx, %ax
	idivw %ax
	idivw %ax, %ax
	idivw %dx
	idivw %dx, %ax
	idivw 12(%ebx,%esi,4)
	idivw 12(%ebx,%esi,4), %ax
	idivw sym
	idivw sym, %ax
	idivl %ebx
	idivl %ebx, %eax
	idivl %eax
	idivl %eax, %eax
	idivl 12(%ebx,%esi,4)
	idivl 12(%ebx,%esi,4), %eax
	idivl sym
	idivl sym, %eax
	bswap %ebx
	bswap %eax
	bswapl %ebx
	bswapl %eax
	imul $1, %bx, %bx
	imul $1, %bx, %ax
	imul $1, %ebx, %ebx
	imul $1, %ebx, %eax
	imul $1, %eax, %ebx
	imul $1, %eax, %eax
	imul $1, 12(%ebx,%esi,4), %bx
	imul $1, 12(%ebx,%esi,4), %ax
	imul $1, 12(%ebx,%esi,4), %ebx
	imul $1, 12(%ebx,%esi,4), %eax
	imul $1, sym, %bx
	imul $1, sym, %ax
	imul $1, sym, %ebx
	imul $1, sym, %eax
	imul $3, %bx, %bx
	imul $3, %bx, %ax
	imul $3, %ebx, %ebx
	imul $3, %ebx, %eax
	imul $3, %eax, %ebx
	imul $3, %eax, %eax
	imul $3, 12(%ebx,%esi,4), %bx
	imul $3, 12(%ebx,%esi,4), %ax
	imul $3, 12(%ebx,%esi,4), %ebx
	imul $3, 12(%ebx,%esi,4), %eax
	imul $3, sym, %bx
	imul $3, sym, %ax
	imul $3, sym, %ebx
	imul $3, sym, %eax
	imul $100, %bx, %bx
	imul $100, %bx, %ax
	imul $100, %ebx, %ebx
	imul $100, %ebx, %eax
	imul $100, %eax, %ebx
	imul $100, %eax, %eax
	imul $100, 12(%ebx,%esi,4), %bx
	imul $100, 12(%ebx,%esi,4), %ax
	imul $100, 12(%ebx,%esi,4), %ebx
	imul $100, 12(%ebx,%esi,4), %eax
	imul $100, sym, %bx
	imul $100, sym, %ax
	imul $100, sym, %ebx
	imul $100, sym, %eax
	imul $-100, %bx, %bx
	imul $-100, %bx, %ax
	imul $-100, %ebx, %ebx
	imul $-100, %ebx, %eax
	imul $-100, %eax, %ebx
	imul $-100, %eax, %eax
	imul $-100, 12(%ebx,%esi,4), %bx
	imul $-100, 12(%ebx,%esi,4), %ax
	imul $-100, 12(%ebx,%esi,4), %ebx
	imul $-100, 12(%ebx,%esi,4), %eax
	imul $-100, sym, %bx
	imul $-100, sym, %ax
	imul $-100, sym, %ebx
	imul $-100, sym, %eax
	imul $1000, %bx, %bx
	imul $1000, %bx, %ax
	imul $1000, %ebx, %ebx
	imul $1000, %ebx, %eax
	imul $1000, %eax, %ebx
	imul $1000, %eax, %eax
	imul $1000, 12(%ebx,%esi,4), %bx
	imul $1000, 12(%ebx,%esi,4), %ax
	imul $1000, 12(%ebx,%esi,4), %ebx
	imul $1000, 12(%ebx,%esi,4), %eax
	imul $1000, sym, %bx
	imul $1000, sym, %ax
	imul $1000, sym, %ebx
	imul $1000, sym, %eax
	imul $100000, %ebx, %ebx
	imul $100000, %ebx, %eax
	imul $100000, %eax, %ebx
	imul $100000, %eax, %eax
	imul $100000, 12(%ebx,%esi,4), %ebx
	imul $100000, 12(%ebx,%esi,4), %eax
	imul $100000, sym, %ebx
	imul $100000, sym, %eax
	imul $sym, %ebx, %ebx
	imul $sym, %ebx, %eax
	imul $sym, %eax, %ebx
	imul $sym, %eax, %eax
	imul $sym, 12(%ebx,%esi,4), %ebx
	imul $sym, 12(%ebx,%esi,4), %eax
	imul $sym, sym, %ebx
	imul $sym, sym, %eax
	imulw $1, %bx, %bx
	imulw $1, %bx, %ax
	imulw $1, 12(%ebx,%esi,4), %bx
	imulw $1, 12(%ebx,%esi,4), %ax
	imulw $1, sym, %bx
	imulw $1, sym, %ax
	imulw $3, %bx, %bx
	imulw $3, %bx, %ax
	imulw $3, 12(%ebx,%esi,4), %bx
	imulw $3, 12(%ebx,%esi,4), %ax
	imulw $3, sym, %bx
	imulw $3, sym, %ax
	imulw $100, %bx, %bx
	imulw $100, %bx, %ax
	imulw $100, 12(%ebx,%esi,4), %bx
	imulw $100, 12(%ebx,%esi,4), %ax
	imulw $100, sym, %bx
	imulw $100, sym, %ax
	imulw $-100, %bx, %bx
	imulw $-100, %bx, %ax
	imulw $-100, 12(%ebx,%esi,4), %bx
	imulw $-100, 12(%ebx,%esi,4), %ax
	imulw $-100, sym, %bx
	imulw $-100, sym, %ax
	imulw $1000, %bx, %bx
	imulw $1000, %bx, %ax
	imulw $1000, 12(%ebx,%esi,4), %bx
	imulw $1000, 12(%ebx,%esi,4), %ax
	imulw $1000, sym, %bx
	imulw $1000, sym, %ax
	imull $1, %ebx, %ebx
	imull $1, %ebx, %eax
	imull $1, %eax, %ebx
	imull $1, %eax, %eax
	imull $1, 12(%ebx,%esi,4), %ebx
	imull $1, 12(%ebx,%esi,4), %eax
	imull $1, sym, %ebx
	imull $1, sym, %eax
	imull $3, %ebx, %ebx
	imull $3, %ebx, %eax
	imull $3, %eax, %ebx
	imull $3, %eax, %eax
	imull $3, 12(%ebx,%esi,4), %ebx
	imull $3, 12(%ebx,%esi,4), %eax
	imull $3, sym, %ebx
	imull $3, sym, %eax
	imull $100, %ebx, %ebx
	imull $100, %ebx, %eax
	imull $100, %eax, %ebx
	imull $100, %eax, %eax
	imull $100, 12(%ebx,%esi,4), %ebx
	imull $100, 12(%ebx,%esi,4), %eax
	imull $100, sym, %ebx
	imull $100, sym, %eax
	imull $-100, %ebx, %ebx
	imull $-100, %ebx, %eax
	imull $-100, %eax, %ebx
	imull $-100, %eax, %eax
	imull $-100, 12(%ebx,%esi,4), %ebx
	imull $-100, 12(%ebx,%esi,4), %eax
	imull $-100, sym, %ebx
	imull $-100, sym, %eax
	imull $1000, %ebx, %ebx
	imull $1000, %ebx, %eax
	imull $1000, %eax, %ebx
	imull $1000, %eax, %eax
	imull $1000, 12(%ebx,%esi,4), %ebx
	imull $1000, 12(%ebx,%esi,4), %eax
	imull $1000, sym, %ebx
	imull $1000, sym, %eax
	imull $100000, %ebx, %ebx
	imull $100000, %ebx, %eax
	imull $100000, %eax, %ebx
	imull $100000, %eax, %eax
	imull $100000, 12(%ebx,%esi,4), %ebx
	imull $100000, 12(%ebx,%esi,4), %eax
	imull $100000, sym, %ebx
	imull $100000, sym, %eax
	imull $sym, %ebx, %ebx
	imull $sym, %ebx, %eax
	imull $sym, %eax, %ebx
	imull $sym, %eax, %eax
	imull $sym, 12(%ebx,%esi,4), %ebx
	imull $sym, 12(%ebx,%esi,4), %eax
	imull $sym, sym, %ebx
	imull $sym, sym, %eax
	shld $1, %bx, %bx
	shld $1, %bx, %ax
	shld $1, %bx, 12(%ebx,%esi,4)
	shld $1, %ebx, %ebx
	shld $1, %ebx, %eax
	shld $1, %ebx, 12(%ebx,%esi,4)
	shld $1, %eax, %ebx
	shld $1, %eax, %eax
	shld $1, %eax, 12(%ebx,%esi,4)
	shld $3, %bx, %bx
	shld $3, %bx, %ax
	shld $3, %bx, 12(%ebx,%esi,4)
	shld $3, %ebx, %ebx
	shld $3, %ebx, %eax
	shld $3, %ebx, 12(%ebx,%esi,4)
	shld $3, %eax, %ebx
	shld $3, %eax, %eax
	shld $3, %eax, 12(%ebx,%esi,4)
	shld $100, %bx, %bx
	shld $100, %bx, %ax
	shld $100, %bx, 12(%ebx,%esi,4)
	shld $100, %ebx, %ebx
	shld $100, %ebx, %eax
	shld $100, %ebx, 12(%ebx,%esi,4)
	shld $100, %eax, %ebx
	shld $100, %eax, %eax
	shld $100, %eax, 12(%ebx,%esi,4)
	shld $-100, %bx, %bx
	shld $-100, %bx, %ax
	shld $-100, %bx, 12(%ebx,%esi,4)
	shld $-100, %ebx, %ebx
	shld $-100, %ebx, %eax
	shld $-100, %ebx, 12(%ebx,%esi,4)
	shld $-100, %eax, %ebx
	shld $-100, %eax, %eax
	shld $-100, %eax, 12(%ebx,%esi,4)
	shld %cl, %bx, %bx
	shld %cl, %bx, %ax
	shld %cl, %bx, 12(%ebx,%esi,4)
	shld %cl, %ebx, %ebx
	shld %cl, %ebx, %eax
	shld %cl, %ebx, 12(%ebx,%esi,4)
	shld %cl, %eax, %ebx
	shld %cl, %eax, %eax
	shld %cl, %eax, 12(%ebx,%esi,4)
	shldw $1, %bx, %bx
	shldw $1, %bx, %ax
	shldw $1, %bx, 12(%ebx,%esi,4)
	shldw $3, %bx, %bx
	shldw $3, %bx, %ax
	shldw $3, %bx, 12(%ebx,%esi,4)
	shldw $100, %bx, %bx
	shldw $100, %bx, %ax
	shldw $100, %bx, 12(%ebx,%esi,4)
	shldw $-100, %bx, %bx
	shldw $-100, %bx, %ax
	shldw $-100, %bx, 12(%ebx,%esi,4)
	shldw %cl, %bx, %bx
	shldw %cl, %bx, %ax
	shldw %cl, %bx, 12(%ebx,%esi,4)
	shldl $1, %ebx, %ebx
	shldl $1, %ebx, %eax
	shldl $1, %ebx, 12(%ebx,%esi,4)
	shldl $1, %eax, %ebx
	shldl $1, %eax, %eax
	shldl $1, %eax, 12(%ebx,%esi,4)
	shldl $3, %ebx, %ebx
	shldl $3, %ebx, %eax
	shldl $3, %ebx, 12(%ebx,%esi,4)
	shldl $3, %eax, %ebx
	shldl $3, %eax, %eax
	shldl $3, %eax, 12(%ebx,%esi,4)
	shldl $100, %ebx, %ebx
	shldl $100, %ebx, %eax
	shldl $100, %ebx, 12(%ebx,%esi,4)
	shldl $100, %eax, %ebx
	shldl $100, %eax, %eax
	shldl $100, %eax, 12(%ebx,%esi,4)
	shldl $-100, %ebx, %ebx
	shldl $-100, %ebx, %eax
	shldl $-100, %ebx, 12(%ebx,%esi,4)
	shldl $-100, %eax, %ebx
	shldl $-100, %eax, %eax
	shldl $-100, %eax, 12(%ebx,%esi,4)
	shldl %cl, %ebx, %ebx
	shldl %cl, %ebx, %eax
	shldl %cl, %ebx, 12(%ebx,%esi,4)
	shldl %cl, %eax, %ebx
	shldl %cl, %eax, %eax
	shldl %cl, %eax, 12(%ebx,%esi,4)
	shrd $1, %bx, %bx
	shrd $1, %bx, %ax
	shrd $1, %bx, 12(%ebx,%esi,4)
	shrd $1, %ebx, %ebx
	shrd $1, %ebx, %eax
	shrd $1, %ebx, 12(%ebx,%esi,4)
	shrd $1, %eax, %ebx
	shrd $1, %eax, %eax
	shrd $1, %eax, 12(%ebx,%esi,4)
	shrd $3, %bx, %bx
	shrd $3, %bx, %ax
	shrd $3, %bx, 12(%ebx,%esi,4)
	shrd $3, %ebx, %ebx
	shrd $3, %ebx, %eax
	shrd $3, %ebx, 12(%ebx,%esi,4)
	shrd $3, %eax, %ebx
	shrd $3, %eax, %eax
	shrd $3, %eax, 12(%ebx,%esi,4)
	shrd $100, %bx, %bx
	shrd $100, %bx, %ax
	shrd $100, %bx, 12(%ebx,%esi,4)
	shrd $100, %ebx, %ebx
	shrd $100, %ebx, %eax
	shrd $100, %ebx, 12(%ebx,%esi,4)
	shrd $100, %eax, %ebx
	shrd $100, %eax, %eax
	shrd $100, %eax, 12(%ebx,%esi,4)
	shrd $-100, %bx, %bx
	shrd $-100, %bx, %ax
	shrd $-100, %bx, 12(%ebx,%esi,4)
	shrd $-100, %ebx, %ebx
	shrd $-100, %ebx, %eax
	shrd $-100, %ebx, 12(%ebx,%esi,4)
	shrd $-100, %eax, %ebx
	shrd $-100, %eax, %eax
	shrd $-100, %eax, 12(%ebx,%esi,4)
	shrd %cl, %bx, %bx
	shrd %cl, %bx, %ax
	shrd %cl, %bx, 12(%ebx,%esi,4)
	shrd %cl, %ebx, %ebx
	shrd %cl, %ebx, %eax
	shrd %cl, %ebx, 12(%ebx,%esi,4)
	shrd %cl, %eax, %ebx
	shrd %cl, %eax, %eax
	shrd %cl, %eax, 12(%ebx,%esi,4)
	shrdw $1, %bx, %bx
	shrdw $1, %bx, %ax
	shrdw $1, %bx, 12(%ebx,%esi,4)
	shrdw $3, %bx, %bx
	shrdw $3, %bx, %ax
	shrdw $3, %bx, 12(%ebx,%esi,4)
	shrdw $100, %bx, %bx
	shrdw $100, %bx, %ax
	shrdw $100, %bx, 12(%ebx,%esi,4)
	shrdw $-100, %bx, %bx
	shrdw $-100, %bx, %ax
	shrdw $-100, %bx, 12(%ebx,%esi,4)
	shrdw %cl, %bx, %bx
	shrdw %cl, %bx, %ax
	shrdw %cl, %bx, 12(%ebx,%esi,4)
	shrdl $1, %ebx, %ebx
	shrdl $1, %ebx, %eax
	shrdl $1, %ebx, 12(%ebx,%esi,4)
	shrdl $1, %eax, %ebx
	shrdl $1, %eax, %eax
	shrdl $1, %eax, 12(%ebx,%esi,4)
	shrdl $3, %ebx, %ebx
	shrdl $3, %ebx, %eax
	shrdl $3, %ebx, 12(%ebx,%esi,4)
	shrdl $3, %eax, %ebx
	shrdl $3, %eax, %eax
	shrdl $3, %eax, 12(%ebx,%esi,4)
	shrdl $100, %ebx, %ebx
	shrdl $100, %ebx, %eax
	shrdl $100, %ebx, 12(%ebx,%esi,4)
	shrdl $100, %eax, %ebx
	shrdl $100, %eax, %eax
	shrdl $100, %eax, 12(%ebx,%esi,4)
	shrdl $-100, %ebx, %ebx
	shrdl $-100, %ebx, %eax
	shrdl $-100, %ebx, 12(%ebx,%esi,4)
	shrdl $-100, %eax, %ebx
	shrdl $-100, %eax, %eax
	shrdl $-100, %eax, 12(%ebx,%esi,4)
	shrdl %cl, %ebx, %ebx
	shrdl %cl, %ebx, %eax
	shrdl %cl, %ebx, 12(%ebx,%esi,4)
	shrdl %cl, %eax, %ebx
	shrdl %cl, %eax, %eax
	shrdl %cl, %eax, 12(%ebx,%esi,4)
	cltd
	cwtl
	cbtw
	cwtd
	cdq
	cwde
	cbw
	cwd
	leave
	nop
	hlt
	cld
	std
	clc
	stc
	cmc
	cli
	sti
	sahf
	lahf
	int3
	into
	iret
	ud2
	cpuid
	rdtsc
	ret
	pusha
	popa
	pushf
	popf
	pushal
	popal
	pushfl
	popfl
	pushfw
	popfw
	movsb
	movsw
	movsl
	cmpsb
	cmpsw
	cmpsl
	stosb
	stosw
	stosl
	lodsb
	lodsw
	lodsl
	scasb
	scasw
	scasl
	fwait
	wait
	rep movsb
	rep movsw
	rep movsl
	rep stosb
	rep stosw
	rep stosl
	repe cmpsb
	repz cmpsl
	repne scasb
	repnz scasl
	rep; movsb
	lock incl (%ebx)
	lock xaddl %eax, (%ebx)
	rep
	lock incw (%ebx)
	repe cmpsw
	rep lodsw
	lock addw $1000, (%ebx)
	ret $0
	ret $1
	ret $3
	ret $4
	ret $128
	ret $255
	ret $256
	ret $65535
	ret $-1
	int $0
	int $1
	int $3
	int $4
	int $128
	int $255
	int $-1
	enter $4, $1
	enter $65535, $31
	jmp back
	jmp sym
	jmp sym+4
	jmp *%ebx
	jmp *12(%ebx)
	jmp *sym
	jmp *sym(,%eax,4)
	jmp 0x1234
	call back
	call sym
	call sym+4
	call *%ebx
	call *12(%ebx)
	call *sym
	call *sym(,%eax,4)
	call 0x1234
	jo back
	jo sym
	jo sym+4
	jo 0x1234
	jno back
	jno sym
	jno sym+4
	jno 0x1234
	jb back
	jb sym
	jb sym+4
	jb 0x1234
	jc back
	jc sym
	jc sym+4
	jc 0x1234
	jnae back
	jnae sym
	jnae sym+4
	jnae 0x1234
	jnb back
	jnb sym
	jnb sym+4
	jnb 0x1234
	jnc back
	jnc sym
	jnc sym+4
	jnc 0x1234
	jae back
	jae sym
	jae sym+4
	jae 0x1234
	je back
	je sym
	je sym+4
	je 0x1234
	jz back
	jz sym
	jz sym+4
	jz 0x1234
	jne back
	jne sym
	jne sym+4
	jne 0x1234
	jnz back
	jnz sym
	jnz sym+4
	jnz 0x1234
	jbe back
	jbe sym
	jbe sym+4
	jbe 0x1234
	jna back
	jna sym
	jna sym+4
	jna 0x1234
	jnbe back
	jnbe sym
	jnbe sym+4
	jnbe 0x1234
	ja back
	ja sym
	ja sym+4
	ja 0x1234
	js back
	js sym
	js sym+4
	js 0x1234
	jns back
	jns sym
	jns sym+4
	jns 0x1234
	jp back
	jp sym
	jp sym+4
	jp 0x1234
	jpe back
	jpe sym
	jpe sym+4
	jpe 0x1234
	jnp back
	jnp sym
	jnp sym+4
	jnp 0x1234
	jpo back
	jpo sym
	jpo sym+4
	jpo 0x1234
	jl back
	jl sym
	jl sym+4
	jl 0x1234
	jnge back
	jnge sym
	jnge sym+4
	jnge 0x1234
	jnl back
	jnl sym
	jnl sym+4
	jnl 0x1234
	jge back
	jge sym
	jge sym+4
	jge 0x1234
	jle back
	jle sym
	jle sym+4
	jle 0x1234
	jng back
	jng sym
	jng sym+4
	jng 0x1234
	jnle back
	jnle sym
	jnle sym+4
	jnle 0x1234
	jg back
	jg sym
	jg sym+4
	jg 0x1234
1:	jecxz 1b ; 1:
1:	jecxz 1f ; 1:
1:	loop 1b ; 1:
1:	loop 1f ; 1:
1:	loope 1b ; 1:
1:	loope 1f ; 1:
1:	loopz 1b ; 1:
1:	loopz 1f ; 1:
1:	loopne 1b ; 1:
1:	loopne 1f ; 1:
1:	loopnz 1b ; 1:
1:	loopnz 1f ; 1:
	seto %bl
	seto %ah
	seto 12(%ebx,%esi,4)
	seto sym
	setno %bl
	setno %ah
	setno 12(%ebx,%esi,4)
	setno sym
	setb %bl
	setb %ah
	setb 12(%ebx,%esi,4)
	setb sym
	setc %bl
	setc %ah
	setc 12(%ebx,%esi,4)
	setc sym
	setnae %bl
	setnae %ah
	setnae 12(%ebx,%esi,4)
	setnae sym
	setnb %bl
	setnb %ah
	setnb 12(%ebx,%esi,4)
	setnb sym
	setnc %bl
	setnc %ah
	setnc 12(%ebx,%esi,4)
	setnc sym
	setae %bl
	setae %ah
	setae 12(%ebx,%esi,4)
	setae sym
	sete %bl
	sete %ah
	sete 12(%ebx,%esi,4)
	sete sym
	setz %bl
	setz %ah
	setz 12(%ebx,%esi,4)
	setz sym
	setne %bl
	setne %ah
	setne 12(%ebx,%esi,4)
	setne sym
	setnz %bl
	setnz %ah
	setnz 12(%ebx,%esi,4)
	setnz sym
	setbe %bl
	setbe %ah
	setbe 12(%ebx,%esi,4)
	setbe sym
	setna %bl
	setna %ah
	setna 12(%ebx,%esi,4)
	setna sym
	setnbe %bl
	setnbe %ah
	setnbe 12(%ebx,%esi,4)
	setnbe sym
	seta %bl
	seta %ah
	seta 12(%ebx,%esi,4)
	seta sym
	sets %bl
	sets %ah
	sets 12(%ebx,%esi,4)
	sets sym
	setns %bl
	setns %ah
	setns 12(%ebx,%esi,4)
	setns sym
	setp %bl
	setp %ah
	setp 12(%ebx,%esi,4)
	setp sym
	setpe %bl
	setpe %ah
	setpe 12(%ebx,%esi,4)
	setpe sym
	setnp %bl
	setnp %ah
	setnp 12(%ebx,%esi,4)
	setnp sym
	setpo %bl
	setpo %ah
	setpo 12(%ebx,%esi,4)
	setpo sym
	setl %bl
	setl %ah
	setl 12(%ebx,%esi,4)
	setl sym
	setnge %bl
	setnge %ah
	setnge 12(%ebx,%esi,4)
	setnge sym
	setnl %bl
	setnl %ah
	setnl 12(%ebx,%esi,4)
	setnl sym
	setge %bl
	setge %ah
	setge 12(%ebx,%esi,4)
	setge sym
	setle %bl
	setle %ah
	setle 12(%ebx,%esi,4)
	setle sym
	setng %bl
	setng %ah
	setng 12(%ebx,%esi,4)
	setng sym
	setnle %bl
	setnle %ah
	setnle 12(%ebx,%esi,4)
	setnle sym
	setg %bl
	setg %ah
	setg 12(%ebx,%esi,4)
	setg sym
	fld %st
	fld %st(2)
	fld %st(0)
	flds 12(%ebx,%esi,4)
	flds sym
	fldl 12(%ebx,%esi,4)
	fldl sym
	fldt 12(%ebx,%esi,4)
	fldt sym
	fst %st
	fst %st(2)
	fst %st(0)
	fsts 12(%ebx,%esi,4)
	fsts sym
	fstl 12(%ebx,%esi,4)
	fstl sym
	fstp %st
	fstp %st(2)
	fstp %st(0)
	fstps 12(%ebx,%esi,4)
	fstps sym
	fstpl 12(%ebx,%esi,4)
	fstpl sym
	fstpt 12(%ebx,%esi,4)
	fstpt sym
	filds 12(%ebx,%esi,4)
	filds sym
	fildl 12(%ebx,%esi,4)
	fildl sym
	fildll 12(%ebx,%esi,4)
	fildll sym
	fildq 12(%ebx,%esi,4)
	fildq sym
	fists 12(%ebx,%esi,4)
	fists sym
	fistl 12(%ebx,%esi,4)
	fistl sym
	fistps 12(%ebx,%esi,4)
	fistps sym
	fistpl 12(%ebx,%esi,4)
	fistpl sym
	fistpll 12(%ebx,%esi,4)
	fistpll sym
	fistpq 12(%ebx,%esi,4)
	fistpq sym
	fcom
	fcom %st
	fcom %st(2)
	fcom %st(0)
	fcoms 12(%ebx,%esi,4)
	fcoms sym
	fcoml 12(%ebx,%esi,4)
	fcoml sym
	fcomp
	fcomp %st
	fcomp %st(2)
	fcomp %st(0)
	fcomps 12(%ebx,%esi,4)
	fcomps sym
	fcompl 12(%ebx,%esi,4)
	fcompl sym
	fucom
	fucom %st
	fucom %st(2)
	fucom %st(0)
	fucomp
	fucomp %st
	fucomp %st(2)
	fucomp %st(0)
	fxch
	fxch %st
	fxch %st(2)
	fxch %st(0)
	ffree %st
	ffree %st(2)
	ffree %st(0)
	fadd
	fadd %st
	fadd %st(2)
	fadd %st(0)
	fadd %st, %st(2)
	fadd %st(2), %st
	fadd %st, %st
	fadd %st, %st(0)
	fadds 12(%ebx,%esi,4)
	fadds sym
	faddl 12(%ebx,%esi,4)
	faddl sym
	fmul
	fmul %st
	fmul %st(2)
	fmul %st(0)
	fmul %st, %st(2)
	fmul %st(2), %st
	fmul %st, %st
	fmul %st, %st(0)
	fmuls 12(%ebx,%esi,4)
	fmuls sym
	fmull 12(%ebx,%esi,4)
	fmull sym
	fsub
	fsub %st
	fsub %st(2)
	fsub %st(0)
	fsub %st, %st(2)
	fsub %st(2), %st
	fsub %st, %st
	fsub %st, %st(0)
	fsubs 12(%ebx,%esi,4)
	fsubs sym
	fsubl 12(%ebx,%esi,4)
	fsubl sym
	fsubr
	fsubr %st
	fsubr %st(2)
	fsubr %st(0)
	fsubr %st, %st(2)
	fsubr %st(2), %st
	fsubr %st, %st
	fsubr %st, %st(0)
	fsubrs 12(%ebx,%esi,4)
	fsubrs sym
	fsubrl 12(%ebx,%esi,4)
	fsubrl sym
	fdiv
	fdiv %st
	fdiv %st(2)
	fdiv %st(0)
	fdiv %st, %st(2)
	fdiv %st(2), %st
	fdiv %st, %st
	fdiv %st, %st(0)
	fdivs 12(%ebx,%esi,4)
	fdivs sym
	fdivl 12(%ebx,%esi,4)
	fdivl sym
	fdivr
	fdivr %st
	fdivr %st(2)
	fdivr %st(0)
	fdivr %st, %st(2)
	fdivr %st(2), %st
	fdivr %st, %st
	fdivr %st, %st(0)
	fdivrs 12(%ebx,%esi,4)
	fdivrs sym
	fdivrl 12(%ebx,%esi,4)
	fdivrl sym
	faddp
	faddp %st
	faddp %st(2)
	faddp %st(0)
	faddp %st, %st(2)
	faddp %st, %st
	faddp %st, %st(0)
	fmulp
	fmulp %st
	fmulp %st(2)
	fmulp %st(0)
	fmulp %st, %st(2)
	fmulp %st, %st
	fmulp %st, %st(0)
	fsubp
	fsubp %st
	fsubp %st(2)
	fsubp %st(0)
	fsubp %st, %st(2)
	fsubp %st, %st
	fsubp %st, %st(0)
	fsubrp
	fsubrp %st
	fsubrp %st(2)
	fsubrp %st(0)
	fsubrp %st, %st(2)
	fsubrp %st, %st
	fsubrp %st, %st(0)
	fdivp
	fdivp %st
	fdivp %st(2)
	fdivp %st(0)
	fdivp %st, %st(2)
	fdivp %st, %st
	fdivp %st, %st(0)
	fdivrp
	fdivrp %st
	fdivrp %st(2)
	fdivrp %st(0)
	fdivrp %st, %st(2)
	fdivrp %st, %st
	fdivrp %st, %st(0)
	fiadds 12(%ebx,%esi,4)
	fiadds sym
	fiaddl 12(%ebx,%esi,4)
	fiaddl sym
	fimuls 12(%ebx,%esi,4)
	fimuls sym
	fimull 12(%ebx,%esi,4)
	fimull sym
	ficoms 12(%ebx,%esi,4)
	ficoms sym
	ficoml 12(%ebx,%esi,4)
	ficoml sym
	ficomps 12(%ebx,%esi,4)
	ficomps sym
	ficompl 12(%ebx,%esi,4)
	ficompl sym
	fisubs 12(%ebx,%esi,4)
	fisubs sym
	fisubl 12(%ebx,%esi,4)
	fisubl sym
	fisubrs 12(%ebx,%esi,4)
	fisubrs sym
	fisubrl 12(%ebx,%esi,4)
	fisubrl sym
	fidivs 12(%ebx,%esi,4)
	fidivs sym
	fidivl 12(%ebx,%esi,4)
	fidivl sym
	fidivrs 12(%ebx,%esi,4)
	fidivrs sym
	fidivrl 12(%ebx,%esi,4)
	fidivrl sym
	fnstsw
	fnstsw 12(%ebx,%esi,4)
	fnstsw sym
	fnstsw %ax
	fstsw
	fstsw 12(%ebx,%esi,4)
	fstsw sym
	fstsw %ax
	fnstcw 12(%ebx,%esi,4)
	fnstcw sym
	fstcw 12(%ebx,%esi,4)
	fstcw sym
	fldcw 12(%ebx,%esi,4)
	fldcw sym
	fnstenv 12(%ebx,%esi,4)
	fnstenv sym
	fstenv 12(%ebx,%esi,4)
	fstenv sym
	fldenv 12(%ebx,%esi,4)
	fldenv sym
	fnsave 12(%ebx,%esi,4)
	fnsave sym
	fsave 12(%ebx,%esi,4)
	fsave sym
	frstor 12(%ebx,%esi,4)
	frstor sym
	fbld 12(%ebx,%esi,4)
	fbld sym
	fbstp 12(%ebx,%esi,4)
	fbstp sym
	fcompp
	fucompp
	ftst
	fxam
	fchs
	fabs
	fld1
	fldl2t
	fldl2e
	fldpi
	fldlg2
	fldln2
	fldz
	f2xm1
	fyl2x
	fptan
	fpatan
	fxtract
	fprem1
	fdecstp
	fincstp
	fprem
	fyl2xp1
	fsqrt
	fsincos
	frndint
	fscale
	fsin
	fcos
	fnop
	fninit
	finit
	fnclex
	fclex
	movups %xmm1, %xmm2
	movups 12(%ebx), %xmm3
	movups %xmm4, 12(%ebx)
	movsd %xmm1, %xmm2
	movsd 12(%ebx), %xmm3
	movsd %xmm4, 12(%ebx)
	addsd %xmm1, %xmm2
	addsd 12(%ebx), %xmm3
	subsd %xmm1, %xmm2
	subsd 12(%ebx), %xmm3
	mulsd %xmm1, %xmm2
	mulsd 12(%ebx), %xmm3
	divsd %xmm1, %xmm2
	divsd 12(%ebx), %xmm3
	sqrtsd %xmm1, %xmm2
	sqrtsd 12(%ebx), %xmm3
	cvttsd2si %xmm5, %eax
	cvttsd2si 12(%ebx), %eax
	cvtsi2sd 12(%ebx), %xmm3
	cvtsi2sd %eax, %xmm6
	stmxcsr 12(%ebx)
	ldmxcsr 12(%ebx)
