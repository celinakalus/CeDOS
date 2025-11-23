.section .text.realmode
.global int_10h

.code16
int_10h:
	# load arguments
	movw +8(%bp), %ax
	movw +12(%bp), %bx
	movw +16(%bp), %cx

	int $0x10

	ret

