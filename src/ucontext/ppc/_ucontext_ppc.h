#ifndef _UCONTEXT_PPC_H_
#define _UCONTEXT_PPC_H_

/* Verified offsets for 32-bit Darwin PPC ucontext_t and __darwin_mcontext. */
#define UC_MCONTEXT     0x1c

#define MC_SRR0         0x20
#define MC_R1           0x2c
#define MC_R2           0x30
#define MC_R3           0x34
#define MC_R4           0x38
#define MC_R5           0x3c
#define MC_R6           0x40
#define MC_R7           0x44
#define MC_R8           0x48
#define MC_R9           0x4c
#define MC_R10          0x50
#define MC_R13          0x5c
#define MC_R14          0x60
#define MC_R15          0x64
#define MC_R16          0x68
#define MC_R17          0x6c
#define MC_R18          0x70
#define MC_R19          0x74
#define MC_R20          0x78
#define MC_R21          0x7c
#define MC_R22          0x80
#define MC_R23          0x84
#define MC_R24          0x88
#define MC_R25          0x8c
#define MC_R26          0x90
#define MC_R27          0x94
#define MC_R28          0x98
#define MC_R29          0x9c
#define MC_R30          0xa0
#define MC_R31          0xa4
#define MC_CR           0xa8
#define MC_LR           0xb0
#define MC_VRSAVE       0xbc

#define MC_F14          0x130
#define MC_FPSCR_PAD    0x1c0

/* The vector state, which is only word aligned. */
#define MC_VR0          0x1c8
#define MC_VR20         (MC_VR0 + 20*16)
#define MC_VSCR         0x3c8
#define MC_VRVALID      0x3e8
#define MC_SIZE         0x408

#define UC_MCSIZE       0x18
/* v20-v31, the nonvolatile registers, in VRSAVE and __save_vrvalid (v0 is the most significant bit) */
#define VRS_NONVOLATILE 0x0fff
/* The commpage's byte that is not zero if the processor has AltiVec (<machine/cpu_capabilities.h>) */
#define COMMPAGE_ALTIVEC (-32768 + 0x24)
#define VRSAVE          256

#endif /* _UCONTEXT_PPC_H_ */
