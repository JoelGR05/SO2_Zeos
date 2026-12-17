#include <asm.h>

ENTRY(write)
    pushl %ebp
    movl %esp, %ebp

    pushl %ebx

    movl 8(%ebp), %edx
    movl 12(%ebp), %ecx
    movl 16(%ebp), %ebx

    movl $4, %eax

    pushl $return_sysenter

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter:

    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error

    popl %ebx
    popl %ebp
    ret

error:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebx
    popl %ebp
    ret

ENTRY(gettime)
    pushl %ebp
    movl %esp, %ebp

    movl $10, %eax

    pushl $return_sysenter_gt

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_gt:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_gt

    popl %ebp
    ret

error_gt:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret

ENTRY(getpid)
    pushl %ebp
    movl %esp, %ebp

    movl $20, %eax

    pushl $return_sysenter_gp

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_gp:
    popl %ebp
    addl $4, %esp

    popl %ebp
    ret

ENTRY(fork)
    pushl %ebp
    movl %esp, %ebp

    movl $2, %eax

    pushl $return_sysenter_fk

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_fk:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_fk

    popl %ebp
    ret

error_fk:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret

ENTRY(exit)
    pushl %ebp
    movl %esp, %ebp

    movl $1, %eax

    pushl $return_sysenter_ex

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_ex:
    popl %ebp
    addl $4, %esp

    popl %ebp
    ret



ENTRY(read)
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %edx
    movl 12(%ebp), %ecx

    movl $5, %eax

    pushl $return_sysenter_read

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_read:

    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_r

    popl %ebp
    ret

error_r:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret

ENTRY(malloc)
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %edx

    movl $6, %eax

    pushl $return_sysenter_ml

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_ml:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_ml

    popl %ebp
    ret

error_ml:
    negl %eax
    movl %eax, errno

    movl $0, %eax

    popl %ebp
    ret

ENTRY(free)
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %edx

    movl $7, %eax

    pushl $return_sysenter_fr

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_fr:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_fr

    popl %ebp
    ret

error_fr:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret

ENTRY(create_thread)
	pushl %ebp
	movl %esp, %ebp

	pushl %ebx

	movl 8(%ebp), %edx //funció
	movl 12(%ebp), %ecx //arg
	movl 16(%ebp), %ebx //stack

	movl $11, %eax
	pushl $return_sysenter_ct

	pushl %ebp
	movl %esp, %ebp

	sysenter

return_sysenter_ct:
	popl %ebp
	addl $4, %esp

	cmpl $0, %eax
	jl error_ct

	popl %ebx
	popl %ebp
	ret

error_ct:
	negl %eax
	movl %eax, errno

	movl $-1, %eax

	popl %ebx
	popl %ebp
	ret

ENTRY(exit_thread)

	pushl %ebp
	movl %esp, %ebp

	movl $12, %eax

	pushl $return_sysenter_et

	pushl %ebp
	movl %esp, %ebp

	sysenter

return_sysenter_et: // nunca retorna
	popl %ebp
	addl $4, %esp

	popl %ebp
	ret

ENTRY(semCreate)
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %edx

    movl $13, %eax

    pushl $return_sysenter_sc

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_sc:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_sc

    popl %ebp
    ret

error_sc:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret

ENTRY(semWait)
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %edx

    movl $14, %eax

    pushl $return_sysenter_sw

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_sw:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_sw

    popl %ebp
    ret

error_sw:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret

ENTRY(semSignal)
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %edx

    movl $15, %eax

    pushl $return_sysenter_ss

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_ss:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_ss

    popl %ebp
    ret

error_ss:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret

ENTRY(semDestroy)
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %edx

    movl $16, %eax

    pushl $return_sysenter_sd

    pushl %ebp
    movl %esp, %ebp

    sysenter

return_sysenter_sd:
    popl %ebp
    addl $4, %esp

    cmpl $0, %eax
    jl error_sd

    popl %ebp
    ret

error_sd:
    negl %eax
    movl %eax, errno

    movl $-1, %eax

    popl %ebp
    ret
