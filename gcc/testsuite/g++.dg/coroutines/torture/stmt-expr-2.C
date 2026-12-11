// PR c++/102508
// PR c++/115851
// PR c++/121016
// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// Statement-expressions (a GNU extension) that contain await expressions:
// break, continue, goto and co_return out of them, in the conditions of
// if, while, for, do and switch statements, nested statement-expressions and
// control flow inside them.
#include "stmt-expr.h"
static int gx;
struct I3 { int a, b, c; };

// break / continue / goto out of a statement-expression.
#define BODY(AW, AWO, AWAW, RET) \
  for (int i = 0; i < 4; ++i) { \
    int r = Obj (i).v << ({ Obj a (10 + i); if (AW (i) == 1) continue; if (i == 2) break; 1; }); \
    trn ("r", r); \
  } \
  for (int i = 0; i < 3; ++i) { \
    Obj o = (Obj (20 + i), ({ Obj a (30 + i); if (AW (i) == 1) goto out; AWO (40 + i); })); \
    trn ("o", o.v); \
  } \
  out: tr ("out");
CORO (e6)
#undef BODY

// Statement-expressions with awaits in conditions.
#define BODY(AW, AWO, AWAW, RET) \
  if (({ Obj a (1); AW (2); }) == 2) tr ("then"); \
  gx = 0; \
  while (({ Obj a (3); AW (gx); }) < 2) { trn ("w", gx); ++gx; } \
  for (gx = 0; ({ Obj a (4); AW (gx) < 2; }); ({ Obj b (5); gx += AW (1); })) trn ("f", gx); \
  gx = 0; \
  do { trn ("d", gx); } while (({ Obj a (6); ++gx; AW (gx) < 2; })); \
  switch (({ Obj a (7); AW (1); })) { case 1: tr ("one"); break; default: tr ("other"); } \
  while (gx < 5 && ({ Obj a (8); AW (gx) < 4; })) ++gx;
CORO (e7)
#undef BODY

// Nested statement-expressions and nested control flow inside.
#define BODY(AW, AWO, AWAW, RET) \
  int r = ({ Obj a (1); int b = ({ Obj c (2); AW (3); }); b + AW (4); }); trn ("r", r); \
  int s = ({ int t = 0; for (int i = 0; i < 3; ++i) { Obj o (i); t += AW (i); } t; }); trn ("s", s); \
  int u = 1 + ({ Obj a (5); int z = 0; if (AW (6) == 6) z = AW (7); else z = 9; z; }); trn ("u", u); \
  int v = AWAW (({ Obj a (8); Aw{9}; })); trn ("v", v); \
  int w = AWAW (({ Obj a (10); Aw{AW (11)}; })); trn ("w", w);
CORO (e8)
#undef BODY

// Statement-expression in a statement with other awaits; return from inside.
#define BODY(AW, AWO, AWAW, RET) \
  for (int i = 0; i < 3; ++i) { \
    I3 r { AW (i), ({ Obj a (10 + i); if (i == 2) RET; AW (20 + i); }), AW (30 + i) }; \
    trn ("r", r.a + r.b + r.c); \
  }
CORO (e9)
#undef BODY

int main ()
{
  CHECK (e6, 6);
  CHECK (e7, 14);
  CHECK (e8, 9);
  CHECK (e9, 8);
  if (failures)
    abort ();
}
