/* { dg-do compile } */
/* A call through a pointer to a saveallregs function relies on registers
   that an ordinary function changes: -Wcallconv-mismatch diagnoses the
   conversion, but not the opposite one, which is safe.  */

__saveallregs void sar (void);
__saveallregs void sar2 (void);
void plain (void);

typedef __saveallregs void (*sar_t) (void);
typedef void (*plain_t) (void);

sar_t unsafe = plain;		/* { dg-warning "different calling convention" } */
sar_t same = sar;
plain_t safe = sar;

void take_sar (sar_t);
void take_plain (plain_t);

/* Declared without the attribute, defined with it.  */
void late (void);
__saveallregs void late (void) {}

sar_t
give_sar (void)
{
  return plain;			/* { dg-warning "different calling convention" } */
}

void
f (int c)
{
  take_sar (plain);		/* { dg-warning "different calling convention" } */
  take_sar (sar);
  take_plain (sar);
  take_plain (plain);
  same = (sar_t) plain;
  (c ? sar : plain) ();		/* { dg-warning "different calling conventions" } */
  (c ? plain : sar) ();		/* { dg-warning "different calling conventions" } */
  (c ? sar : sar2) ();
}
