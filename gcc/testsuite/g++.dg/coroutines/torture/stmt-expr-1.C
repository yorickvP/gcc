// PR c++/102508
// PR c++/115851
// PR c++/121016
// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// Statement-expressions (a GNU extension) that contain await expressions, in
// full expressions: the statements are evaluated in order, after the operands
// that precede the statement-expression, the variables that they declare are
// destroyed at its end, and its value initializes an object directly.
#include "stmt-expr.h"
static int step, gx;
static bool gc;

// Order of statements in a void statement-expression.
#define BODY(AW, AWO, AWAW, RET) \
  ({ step = 1; trn ("step", step); AW (1); trn ("step", step); }); \
  ({ Obj a (2); AW (3); Obj b (4); trn ("x", a.v + b.v); });
CORO (e1)
#undef BODY

// Value of a statement-expression initializing a scalar.
#define BODY(AW, AWO, AWAW, RET) \
  int v = ({ Obj a (1); AW (2) + a.v; }); trn ("v", v); \
  int w = ({ Obj a (3); Obj (4).v + AW (5); }); trn ("w", w); \
  int u = ({ int r = AW (6); r; }); trn ("u", u);
CORO (e2)
#undef BODY

// Class-typed value, directly constructed.
#define BODY(AW, AWO, AWAW, RET) \
  Obj o = ({ Obj a (1); AWO (2); }); trn ("o", o.v); \
  Obj p = ({ Obj a (3); AW (4); Obj (5); }); trn ("p", p.v); \
  Obj q = ({ Obj a (6); AW (7); a; }); trn ("q", q.v);
CORO (e3)
#undef BODY

// Operands evaluated before the statement-expression; temporaries of the
// enclosing full-expression.
#define BODY(AW, AWO, AWAW, RET) \
  gx = 1; \
  int r = gx << ({ gx = 2; Obj a (3); AW (4); }); trn ("r", r); \
  int s = (Obj (5), ({ Obj a (6); AW (7); }), Obj (8)).v; trn ("s", s); \
  IPair ip { Obj (9).v, ({ Obj a (10); AW (11); }) }; trn ("ip", ip.a * 100 + ip.b); \
  Pair pp { Obj (12), ({ Obj a (13); AWO (14); }) }; trn ("pp", pp.a.v * 100 + pp.b.v); \
  int t = Obj (15).v + use (({ Obj a (16); AWO (17); })); trn ("t", t);
CORO (e4)
#undef BODY

// Conditional, && and ||.
#define BODY(AW, AWO, AWAW, RET) \
  for (int i = 0; i < 2; ++i) { \
    gc = i; \
    int r = gc ? ({ Obj a (1); AW (2); }) : Obj (3).v; trn ("r", r); \
    bool b = gc && ({ Obj a (4); AW (5) != 0; }); trn ("b", b); \
    bool c = gc || ({ Obj a (6); AW (7) != 0; }); trn ("c", c); \
    Obj o = gc ? ({ Obj a (8); AWO (9); }) : Obj (10); trn ("o", o.v); \
  }
CORO (e5)
#undef BODY

int main ()
{
  CHECK (e1, 2);
  CHECK (e2, 3);
  CHECK (e3, 3);
  CHECK (e4, 5);
  CHECK (e5, 8);
  if (failures)
    abort ();
}
