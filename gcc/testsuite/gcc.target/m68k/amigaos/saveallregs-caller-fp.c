/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -m68881 -fomit-frame-pointer" } */
/* With an FPU, the caller of a saveallregs function also keeps values in fp0
   and fp1 across the call, unless fp0 holds the return value.  */

extern __saveallregs void sv (void);
extern __saveallregs double sd (void);

double
both (double a __asm ("fp0"), double b __asm ("fp1"))
{
  sv ();
  return a + b;
}

double
other (double b __asm ("fp1"))
{
  return sd () + b;
}

/* { dg-final { scan-assembler-not {fmovem} } } */
/* { dg-final { scan-assembler-not {-\(sp\)} } } */
