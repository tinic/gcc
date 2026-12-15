/* { dg-do run } */
/* { dg-additional-options "-Wno-callconv-mismatch" } */
/* The caller of a saveallregs function keeps values in the registers that
   the function gives back, and only in those.  Each function overwrites
   d0-d7/a0-a3, and so does a function it calls.  */

extern void abort (void);

__attribute__ ((used, externally_visible)) unsigned long junk[13] = {
  ~0UL, ~1UL, ~2UL, ~3UL, ~4UL, ~5UL, ~6UL, ~7UL, ~8UL, ~9UL, ~10UL, ~11UL, ~12UL
};

/* Not a4, which -fbaserel reserves.  */
#define CLOBBER							\
  __asm__ volatile ("movem.l _junk,%%d0-%%d7/%%a0-%%a3"		\
		    ::: "d0", "d1", "d2", "d3", "d4", "d5", "d6",	\
		      "d7", "a0", "a1", "a2", "a3", "memory")

#define NOIPA __attribute__ ((noipa))
#define SAR NOIPA __saveallregs

struct s4 { short a, b; };
struct s8 { long a, b; };
struct s12 { long a, b, c; };

volatile int g = 1;

NOIPA void plain (void) { CLOBBER; g++; }
SAR void fv (void) { CLOBBER; plain (); }
SAR char fc (void) { CLOBBER; plain (); return g; }
SAR int fi (void) { CLOBBER; plain (); return g; }
SAR volatile int *fp (void) { CLOBBER; plain (); return &g; }
SAR long long fll (void) { CLOBBER; plain (); return ((long long) g << 32) | g; }
SAR float ff (void) { CLOBBER; plain (); return g; }
SAR double fd (void) { CLOBBER; plain (); return g; }
SAR long double fld (void) { CLOBBER; plain (); return g; }
SAR _Complex float fcf (void) { CLOBBER; plain (); return g; }
SAR _Complex double fcd (void) { CLOBBER; plain (); return g; }
SAR struct s4 fs4 (void) { struct s4 r; CLOBBER; plain (); r.a = r.b = g; return r; }
SAR struct s8 fs8 (void) { struct s8 r; CLOBBER; plain (); r.a = r.b = g; return r; }
SAR struct s12 fs12 (void) { struct s12 r; CLOBBER; plain (); r.a = r.b = r.c = g; return r; }
SAR long fargs (long a, long b __asm ("d1"), long *p __asm ("a1"))
{
  CLOBBER;
  plain ();
  return a + b + *p;
}

/* More than the 32 KB a displacement reaches: the prologue and epilogue
   need a register of their own.  */
SAR int
fbig (int n)
{
  volatile char buf[40000];
  CLOBBER;
  buf[n] = 1;
  plain ();
  return buf[n];
}

/* Has ten values live across CALL, more than there are call-saved data or
   address registers alone, and checks them and that CALL returns true.  */
#define TEST(NAME, CALL)						\
NOIPA void								\
NAME (long a, long b, long c, long d, long e,				\
      long *p, long *q, long *r, long *s, long *t)			\
{									\
  a += 1; b += 2; c += 3; d += 4; e += 5;				\
  p += 1; q += 2; r += 3; s += 4; t += 5;				\
  int before = g;							\
  if (!(CALL) || g != before + 1)					\
    abort ();								\
  if (a != 11 || b != 22 || c != 33 || d != 44 || e != 55)		\
    abort ();								\
  if (*p != 101 || *q != 102 || *r != 103 || *s != 104 || *t != 105)	\
    abort ();								\
}

TEST (t_void, (fv (), 1))
TEST (t_char, fc () == (char) g)
TEST (t_int, fi () == g)
TEST (t_int_ignored, (fi (), 1))
TEST (t_ptr, *fp () == g)
TEST (t_ll, fll () == (((long long) g << 32) | g))
TEST (t_ll_ignored, (fll (), 1))
TEST (t_float, ff () == g)
TEST (t_double, fd () == g)
TEST (t_double_ignored, (fd (), 1))
TEST (t_ldouble, fld () == g)
TEST (t_cfloat, fcf () == g)
TEST (t_cdouble, fcd () == g)
TEST (t_s4, fs4 ().b == g)
TEST (t_s8, fs8 ().b == g)
TEST (t_s12, fs12 ().c == g)
TEST (t_s12_ignored, (fs12 (), 1))
TEST (t_args, fargs (1, 2, p) == 104)
TEST (t_big, fbig (39999) == 1)

__saveallregs void (*volatile pv) (void) = fv;
__saveallregs struct s8 (*volatile ps8) (void) = fs8;
TEST (t_indirect, (pv (), 1))
TEST (t_indirect_s8, ps8 ().a == g)

/* An ordinary function through an ordinary pointer keeps nothing, also
   when the pointer was a saveallregs one.  */
__saveallregs void (*volatile pcast) (void)
  = (__saveallregs void (*) (void)) plain;
TEST (t_cast, (((void (*) (void)) pcast) (), 1))

/* A nested function is called through a trampoline, which changes the
   static chain register.  */
#ifndef NO_TRAMPOLINES
NOIPA void
call_nested (__saveallregs void (*f) (void))
{
  register long a __asm ("d0");
  long v[4] = { 1, 2, 3, 4 };
  long *p = v, *q = v + 1;
  __asm__ ("" : "+a" (p), "+a" (q));
  __asm__ ("moveq #7,%0" : "=d" (a));
  f ();
  if (a != 7 || *p != 1 || *q != 2)
    abort ();
}

/* With an argument in a0, the static chain goes in a1.  */
NOIPA void
call_nested_a0 (__saveallregs void (*f) (long *__asm ("a0")))
{
  long v[4] = { 1, 2, 3, 4 };
  long *p = v, *q = v + 1;
  __asm__ ("" : "+a" (p), "+a" (q));
  f (p);
  if (*p != 1 || *q != 2)
    abort ();
}

NOIPA void
t_nested (void)
{
  volatile int count = 0;
  SAR void nested (void) { CLOBBER; count++; }
  SAR void nested_a0 (long *p __asm ("a0")) { CLOBBER; count += *p; }
  call_nested (nested);
  call_nested_a0 (nested_a0);
  if (count != 2)
    abort ();
}
#endif

/* The two have the same body but for the type of F: identical code folding
   must keep both.  */
long
fold_saveallregs (__saveallregs void (*f) (void), long a, long *p)
{
  f ();
  return a * 3 + *p;
}

long
fold_plain (void (*f) (void), long a, long *p)
{
  f ();
  return a * 3 + *p;
}

int
main (void)
{
  static long v[] = { 0, 101, 102, 103, 104, 105 };
#define RUN(NAME) NAME (10, 20, 30, 40, 50, v, v, v, v, v)
  RUN (t_void);
  RUN (t_char);
  RUN (t_int);
  RUN (t_int_ignored);
  RUN (t_ptr);
  RUN (t_ll);
  RUN (t_ll_ignored);
  RUN (t_float);
  RUN (t_double);
  RUN (t_double_ignored);
  RUN (t_ldouble);
  RUN (t_cfloat);
  RUN (t_cdouble);
  RUN (t_s4);
  RUN (t_s8);
  RUN (t_s12);
  RUN (t_s12_ignored);
  RUN (t_args);
  RUN (t_big);
  RUN (t_indirect);
  RUN (t_indirect_s8);
  RUN (t_cast);
#ifndef NO_TRAMPOLINES
  t_nested ();
#endif
  if (fold_saveallregs (fv, 2, v + 1) != 107)
    abort ();
  if (fold_plain (plain, 2, v + 1) != 107)
    abort ();
  return 0;
}
