#if defined(__ppc__)

#include "_ucontext_ppc.h"

.text
.align 2
#ifdef VARIANT_STATIC
.private_extern _getcontext
#else
.globl _getcontext
#endif
_getcontext:
	mflr	r0
	stw	r0, 8(r1)
	mr	r4, r1
	stwu	r1, -64(r1)
	mfcr	r0
	stw	r0, 56(r1)

	bl	_getmcontext
	/* r3 now holds mcontext_t */

	lwz	r0, 72(r1)
	stw	r0, MC_SRR0(r3)
	stw	r0, MC_LR(r3)

	lwz	r0, 56(r1)
	stw	r0, MC_CR(r3)

	addi	r0, r1, 64
	stw	r0, MC_R1(r3)
	stw	r2, MC_R2(r3)

	li	r0, 0
	stw	r0, MC_R3(r3)

	stw	r13, MC_R13(r3)
	stw	r14, MC_R14(r3)
	stw	r15, MC_R15(r3)
	stw	r16, MC_R16(r3)
	stw	r17, MC_R17(r3)
	stw	r18, MC_R18(r3)
	stw	r19, MC_R19(r3)
	stw	r20, MC_R20(r3)
	stw	r21, MC_R21(r3)
	stw	r22, MC_R22(r3)
	stw	r23, MC_R23(r3)
	stw	r24, MC_R24(r3)
	stw	r25, MC_R25(r3)
	stw	r26, MC_R26(r3)
	stw	r27, MC_R27(r3)
	stw	r28, MC_R28(r3)
	stw	r29, MC_R29(r3)
	stw	r30, MC_R30(r3)
	stw	r31, MC_R31(r3)

	stfd	f14, (MC_F14 + 0*8)(r3)
	stfd	f15, (MC_F14 + 1*8)(r3)
	stfd	f16, (MC_F14 + 2*8)(r3)
	stfd	f17, (MC_F14 + 3*8)(r3)
	stfd	f18, (MC_F14 + 4*8)(r3)
	stfd	f19, (MC_F14 + 5*8)(r3)
	stfd	f20, (MC_F14 + 6*8)(r3)
	stfd	f21, (MC_F14 + 7*8)(r3)
	stfd	f22, (MC_F14 + 8*8)(r3)
	stfd	f23, (MC_F14 + 9*8)(r3)
	stfd	f24, (MC_F14 + 10*8)(r3)
	stfd	f25, (MC_F14 + 11*8)(r3)
	stfd	f26, (MC_F14 + 12*8)(r3)
	stfd	f27, (MC_F14 + 13*8)(r3)
	stfd	f28, (MC_F14 + 14*8)(r3)
	stfd	f29, (MC_F14 + 15*8)(r3)
	stfd	f30, (MC_F14 + 16*8)(r3)
	stfd	f31, (MC_F14 + 17*8)(r3)

	mffs	f0
	stfd	f0, MC_FPSCR_PAD(r3)

	/* As setjmp() does: v20-v31 are saved if VRSAVE says that one of them is in use. */
	li	r5, 0
	stw	r5, MC_VRSAVE(r3)
	stw	r5, MC_VRVALID(r3)
	lbz	r4, COMMPAGE_ALTIVEC(0)
	cmpwi	r4, 0
	beq	2f
	mfspr	r4, VRSAVE
	stw	r4, MC_VRSAVE(r3)
	andi.	r4, r4, VRS_NONVOLATILE
	beq	2f

	/* through an aligned buffer on the stack */
	stwu	r1, -(12*16 + 16 + 32)(r1)
	addi	r4, r1, 32
	li	r5, 0*16
	stvx	v20, r5, r4
	li	r5, 1*16
	stvx	v21, r5, r4
	li	r5, 2*16
	stvx	v22, r5, r4
	li	r5, 3*16
	stvx	v23, r5, r4
	li	r5, 4*16
	stvx	v24, r5, r4
	li	r5, 5*16
	stvx	v25, r5, r4
	li	r5, 6*16
	stvx	v26, r5, r4
	li	r5, 7*16
	stvx	v27, r5, r4
	li	r5, 8*16
	stvx	v28, r5, r4
	li	r5, 9*16
	stvx	v29, r5, r4
	li	r5, 10*16
	stvx	v30, r5, r4
	li	r5, 11*16
	stvx	v31, r5, r4
	mfvscr	v0
	li	r5, 12*16
	stvx	v0, r5, r4

	li	r0, 12*4
	mtctr	r0
	addi	r5, r1, 32 - 4
	addi	r6, r3, MC_VR20 - 4
1:	lwzu	r0, 4(r5)
	stwu	r0, 4(r6)
	bdnz	1b
	li	r0, 4
	mtctr	r0
	addi	r6, r3, MC_VSCR - 4
3:	lwzu	r0, 4(r5)
	stwu	r0, 4(r6)
	bdnz	3b
	li	r0, VRS_NONVOLATILE
	stw	r0, MC_VRVALID(r3)
	addi	r1, r1, 12*16 + 16 + 32
2:

	addi	r1, r1, 64
	lwz	r0, 8(r1)
	mtlr	r0
	li	r3, 0
	blr

#endif /* __ppc__ */
