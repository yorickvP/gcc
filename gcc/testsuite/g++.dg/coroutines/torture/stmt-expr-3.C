// PR c++/102508
// PR c++/115851
// PR c++/121016
// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// Statement-expressions (a GNU extension) that contain await expressions:
// switch statements, labels and static variables inside them, in a
// new-expression and a conditional, values of bit-field, reference and
// array type, and in a template.
#include "stmt-expr.h"
static int gx;
struct H { Obj o; int k; H (Obj &&x, int k) : o (static_cast<Obj &&> (x)), k (k) {} };

// switch, labels and a static inside the statement-expression; a new-expression.
#define BODY(AW, AWO, AWAW, RET) \
  int r = 1 + ({ int z = 0; switch (AW (2)) { case 2: { Obj a (3); z = AW (4); break; } default: z = -1; } \
                 static int cnt; ++cnt; again: if (z < 6) { z += AW (1); goto again; } z; }); \
  trn ("r", r); \
  H *h = new H { ({ Obj a (10); AWO (11); }), ({ Obj b (12); AW (13); }) }; \
  trn ("h", h->o.v + h->k); delete h; \
  int q = ({ Obj a (14); AW (15); }) ? ({ Obj b (16); AW (17); }) : 0; trn ("q", q);
CORO (e10)
#undef BODY

// The value is a bit-field, a reference, an array.
struct BF { int a : 4; int b : 4; };
static BF bf = { 3, 5 };
static int arr[3] = { 7, 8, 9 };
#define BODY(AW, AWO, AWAW, RET) \
  int r = ({ Obj a (1); AW (2); bf.a; }) * 10 + ({ Obj b (3); AW (4); bf; }).b; trn ("r", r); \
  int &ref = arr[1]; \
  int s = ({ AW (5); ref; }); trn ("s", s); \
  int *p = ({ AW (6); arr; }); trn ("p", p[2]); \
  long l = ({ Obj c (7); AW (8); }); trn ("l", (int) l);
CORO (e11)
#undef BODY

// Template: the statement-expression is instantiated.
template <typename T> task tmpl_c () {
  T r = ({ Obj a (1); (T) co_await Aw{2}; }) + ({ Obj b (3); T t = co_await Aw{4}; t; });
  trn ("r", (int) r);
  co_return;
}
template <typename T> void tmpl_p () {
  T r = ({ Obj a (1); (T) p_aw (2); }) + ({ Obj b (3); T t = p_aw (4); t; });
  trn ("r", (int) r);
  tr ("ret");
}
#define e12_c tmpl_c<long>
#define e12_p tmpl_p<long>

int main ()
{
  CHECK (e10, 12);
  CHECK (e11, 8);
  CHECK (e12, 2);
  if (failures)
    abort ();
}
