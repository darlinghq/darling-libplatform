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

	/* The vector registers that the context holds: v20-v31 of getcontext(), or all of a signal's context, whose
	 * uc_mcsize leaves the vector state out if the code it interrupted had not used AltiVec. */
	lbz	r4, COMMPAGE_ALTIVEC(0)
	cmpwi	r4, 0
	beq	4f
	lwz	r4, MC_VRSAVE(r11)
	mtspr	VRSAVE, r4
	lwz	r4, UC_MCSIZE(r3)
	cmplwi	r4, MC_SIZE
	blt	4f
	lwz	r7, MC_VRVALID(r11)
	cmpwi	r7, 0
	beq	4f

	/* through an aligned buffer on the stack: v0-v31, then the VSCR */
	stwu	r1, -(33*16 + 32)(r1)
	li	r0, 33*4
	mtctr	r0
	addi	r5, r11, MC_VR0 - 4
	addi	r6, r1, 32 - 4
1:	lwzu	r0, 4(r5)
	stwu	r0, 4(r6)
	bdnz	1b
	addi	r4, r1, 32
	li	r5, 32*16
	lvx	v0, r5, r4
	mtvscr	v0
	addi	r4, r1, 32 + 20*16
	li	r5, 0*16
	lvx	v20, r5, r4
	li	r5, 1*16
	lvx	v21, r5, r4
	li	r5, 2*16
	lvx	v22, r5, r4
	li	r5, 3*16
	lvx	v23, r5, r4
	li	r5, 4*16
	lvx	v24, r5, r4
	li	r5, 5*16
	lvx	v25, r5, r4
	li	r5, 6*16
	lvx	v26, r5, r4
	li	r5, 7*16
	lvx	v27, r5, r4
	li	r5, 8*16
	lvx	v28, r5, r4
	li	r5, 9*16
	lvx	v29, r5, r4
	li	r5, 10*16
	lvx	v30, r5, r4
	li	r5, 11*16
	lvx	v31, r5, r4
	andi.	r0, r7, VRS_NONVOLATILE
	cmplw	r0, r7
	beq	3f
	addi	r4, r1, 32
	li	r5, 0*16
	lvx	v0, r5, r4
	li	r5, 1*16
	lvx	v1, r5, r4
	li	r5, 2*16
	lvx	v2, r5, r4
	li	r5, 3*16
	lvx	v3, r5, r4
	li	r5, 4*16
	lvx	v4, r5, r4
	li	r5, 5*16
	lvx	v5, r5, r4
	li	r5, 6*16
	lvx	v6, r5, r4
	li	r5, 7*16
	lvx	v7, r5, r4
	li	r5, 8*16
	lvx	v8, r5, r4
	li	r5, 9*16
	lvx	v9, r5, r4
	li	r5, 10*16
	lvx	v10, r5, r4
	li	r5, 11*16
	lvx	v11, r5, r4
	li	r5, 12*16
	lvx	v12, r5, r4
	li	r5, 13*16
	lvx	v13, r5, r4
	li	r5, 14*16
	lvx	v14, r5, r4
	li	r5, 15*16
	lvx	v15, r5, r4
	li	r5, 16*16
	lvx	v16, r5, r4
	li	r5, 17*16
	lvx	v17, r5, r4
	li	r5, 18*16
	lvx	v18, r5, r4
	li	r5, 19*16
	lvx	v19, r5, r4
3:	addi	r1, r1, 33*16 + 32
4:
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
