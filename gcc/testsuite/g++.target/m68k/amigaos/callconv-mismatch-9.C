// { dg-do compile }
// The C++ counterpart of gcc.target/m68k/amigaos/callconv-mismatch-9.c.

__saveallregs void sar ();
__saveallregs void sar2 ();
void plain ();

typedef __saveallregs void (*sar_t) ();
typedef void (*plain_t) ();

sar_t unsafe = plain;		// { dg-warning "different calling convention" }
sar_t same = sar;
plain_t safe = sar;

void take_sar (sar_t);
void take_plain (plain_t);

// Declared without the attribute, defined with it.
void late ();
__saveallregs void late () {}

sar_t
give_sar ()
{
  return plain;			// { dg-warning "different calling convention" }
}

void
f (bool c)
{
  take_sar (plain);		// { dg-warning "different calling convention" }
  take_sar (sar);
  take_plain (sar);
  take_plain (plain);
  same = (sar_t) plain;
  (c ? sar : plain) ();		// { dg-warning "different calling conventions" }
  (c ? plain : sar) ();		// { dg-warning "different calling conventions" }
  (c ? sar : sar2) ();
}
