#if defined(__ppc__)

#include "_ucontext_ppc.h"

.text
.align 2
.private_extern __setcontext
__setcontext:
	/* r3 = const ucontext_t *uctx; follow uc_mcontext (like i386) to preserve signal contexts */
	lwz	r11, UC_MCONTEXT(r3)

	lfd	f0, MC_FPSCR_PAD(r11)
	lfd	f14, (MC_F14 + 0*8)(r11)
	lfd	f15, (MC_F14 + 1*8)(r11)
	lfd	f16, (MC_F14 + 2*8)(r11)
	lfd	f17, (MC_F14 + 3*8)(r11)
	lfd	f18, (MC_F14 + 4*8)(r11)
	lfd	f19, (MC_F14 + 5*8)(r11)
	lfd	f20, (MC_F14 + 6*8)(r11)
	lfd	f21, (MC_F14 + 7*8)(r11)
	lfd	f22, (MC_F14 + 8*8)(r11)
	lfd	f23, (MC_F14 + 9*8)(r11)
	lfd	f24, (MC_F14 + 10*8)(r11)
	lfd	f25, (MC_F14 + 11*8)(r11)
	lfd	f26, (MC_F14 + 12*8)(r11)
	lfd	f27, (MC_F14 + 13*8)(r11)
	lfd	f28, (MC_F14 + 14*8)(r11)
	lfd	f29, (MC_F14 + 15*8)(r11)
	lfd	f30, (MC_F14 + 16*8)(r11)
	lfd	f31, (MC_F14 + 17*8)(r11)
	mtfsf	0xff, f0

	lwz	r0, MC_CR(r11)
	mtcrf	0xff, r0
	lwz	r0, MC_LR(r11)
	mtlr	r0
	lwz	r0, MC_SRR0(r11)
	mtctr	r0

	lwz	r2, MC_R2(r11)
	lwz	r3, MC_R3(r11)
	lwz	r4, MC_R4(r11)
	lwz	r5, MC_R5(r11)
	lwz	r6, MC_R6(r11)
	lwz	r7, MC_R7(r11)
	lwz	r8, MC_R8(r11)
	lwz	r9, MC_R9(r11)
	lwz	r10, MC_R10(r11)
	lwz	r13, MC_R13(r11)
	lwz	r14, MC_R14(r11)
	lwz	r15, MC_R15(r11)
	lwz	r16, MC_R16(r11)
	lwz	r17, MC_R17(r11)
	lwz	r18, MC_R18(r11)
	lwz	r19, MC_R19(r11)
	lwz	r20, MC_R20(r11)
	lwz	r21, MC_R21(r11)
	lwz	r22, MC_R22(r11)
	lwz	r23, MC_R23(r11)
	lwz	r24, MC_R24(r11)
	lwz	r25, MC_R25(r11)
	lwz	r26, MC_R26(r11)
	lwz	r27, MC_R27(r11)
	lwz	r28, MC_R28(r11)
	lwz	r29, MC_R29(r11)
	lwz	r30, MC_R30(r11)
	lwz	r31, MC_R31(r11)
	/* Switch sp last so an unblocked signal cannot clobber *r11. */
	lwz	r1, MC_R1(r11)

	bctr

#endif /* __ppc__ */
