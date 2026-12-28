#if defined(__ppc__)

.text
.align 2
.private_extern __ctx_start
__ctx_start:
	/* r3..r10 = args, r30 = start routine, r31 = ucontext_t *ucp */
	mr	r12,r30		/* the ABI wants the target of an indirect call in r12 */
	mtctr	r12
	bctrl
	mr	r3, r31
	bl	__ctx_done
	trap

#endif /* __ppc__ */
