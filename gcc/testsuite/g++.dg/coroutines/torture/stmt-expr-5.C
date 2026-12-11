// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// Statement-expressions (a GNU extension) with a class type that contain an
// await expression, as elements of an aggregate initializer that cannot be
// evaluated ahead of the object it initializes (and so has to be split into
// the initialization of the individual elements), in a new-expression and
// in a temporary.
#include "stmt-expr.h"
#include <new>

struct NSD { Obj o; int k = o.v + 1; };
static NSD *gp;
alignas (NSD) static unsigned char buf[sizeof (NSD)];

#define BODY(AW, AWO, AWAW, RET) \
  { NSD *p = new NSD{ ({ AWO (1); }) }; trn ("p", p->k); delete p; } \
  { NSD *p = new NSD{ ({ Obj a (2); AWO (3); }) }; trn ("p", p->k); delete p; } \
  { Pair *q = new Pair{ Obj (4), ({ Obj a (5); AWO (6); }) }; \
    trn ("q", q->a.v + q->b.v); delete q; } \
  gp = new NSD{ ({ int z = 0; AWO (7 + z); }) }; trn ("g", gp->k); delete gp; \
  gp = new (buf) NSD{ ({ AWO (8); }) }; trn ("g", gp->k); gp->~NSD (); \
  int k = NSD{ ({ Obj a (9); AWO (10); }) }.k; trn ("k", k); \
  int u = use (({ AWO (11); })); trn ("u", u);
CORO (g1)
#undef BODY

int main ()
{
  CHECK (g1, 8);
  if (failures)
    abort ();
}
