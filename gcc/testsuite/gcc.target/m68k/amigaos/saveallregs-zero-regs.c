/* { dg-do compile } */
/* { dg-options "-O2 -fzero-call-used-regs=all" } */
/* A saveallregs function gives back every register, so it has no
   call-used registers to zero but those of its return value.  */

__saveallregs void f (void) {}

/* { dg-final { scan-assembler-not {moveq #0} } } */
/* { dg-final { scan-assembler-not {sub\.l a[01],a[01]} } } */
