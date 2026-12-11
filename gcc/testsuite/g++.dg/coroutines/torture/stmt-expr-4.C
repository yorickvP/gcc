// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// Statement-expressions (a GNU extension) with a single statement that
// contains an await expression or a co_return statement, as operands of an
// expression.  The front end used to represent the body of such a
// statement-expression by that statement alone (unless -g added debug
// statements to it), so that the coroutine transformation took it for an
// ordinary operand: a co_return statement reached the gimplifier, an await
// expression in a loop was moved out of it, a switch statement was rejected,
// and the temporaries of the value were destroyed at the end of the
// enclosing full expression rather than at the end of the
// statement-expression.
#include "stmt-expr.h"
static int gx;
static bool gc;

// co_return statements; SEL selects the one that is executed.
static int sel;
#define BODY(AW, AWO, AWAW, RET) \
  for (int i = 0; i < 2; ++i) { \
    gc = i; \
    int v = (({ if (sel == 1) RET; }), AW (1)); trn ("v", v); \
    int w = gc ? (({ if (sel == 2) RET; }), 2) : AW (3); trn ("w", w); \
    !gc ? ({ if (sel == 3) RET; }) : (void) AW (4); tr ("x"); \
    (void) (gc && (({ if (sel == 4) RET; }), AW (5))); tr ("y"); \
    int z = AW (6) + (gc ? (({ if (sel == 5) RET; }), 7) : 8); trn ("z", z); \
  } \
  int u = (({ RET; }), AW (9)); trn ("u", u);
CORO (f1)
#undef BODY

// Loops and a switch statement.
#define BODY(AW, AWO, AWAW, RET) \
  gx = 0; \
  int a = (({ while (gx < 3) gx += AW (1); }), AW (2)); trn ("a", a * 10 + gx); \
  gx = 0; \
  int b = (({ do gx += AW (1); while (gx < 3); }), AW (2)); trn ("b", b * 10 + gx); \
  int c = (({ for (gx = 0; gx < 3; ) gx += AW (1); }), AW (2)); trn ("c", c * 10 + gx); \
  gx = 0; \
  int d = (({ switch (gx) { case 0: gx = AW (3); } }), AW (2)); trn ("d", d * 10 + gx); \
  gx = 0; \
  int e = AW (2) + ({ while (gx < 3) gx += AW (1); gx; }); trn ("e", e);
CORO (f2)
#undef BODY

// The temporaries of the value are destroyed at the end of the
// statement-expression.
#define BODY(AW, AWO, AWAW, RET) \
  int q = ({ AW (1) + Obj (2).v; }) + Obj (3).v; trn ("q", q); \
  int r = ({ AW (4) + Obj (5).v; }) ? Obj (6).v : 7; trn ("r", r); \
  int s = use (Obj (({ AW (8) + Obj (9).v; }))); trn ("s", s); \
  bool t = ({ AW (10) + Obj (11).v; }) && Obj (12).v; trn ("t", t); \
  if (({ AW (13) + Obj (14).v; }) + Obj (15).v) tr ("then"); \
  int k = ({ AWO (16); }).v + Obj (17).v; trn ("k", k); \
  Obj o = ({ AWO (18); }); trn ("o", o.v);
CORO (f3)
#undef BODY

// In an arm of a conditional expression whose value is assigned to, or
// initializes, a variable.
#define BODY(AW, AWO, AWAW, RET) \
  for (int i = 0; i < 2; ++i) { \
    gc = i; \
    gx = gc ? ({ AW (1) + Obj (2).v; }) : 3; trn ("gx", gx); \
    gx = gc ? Obj (4).v : ({ AW (5); }); trn ("gx", gx); \
    gx = gc ? ({ AW (6); }) : ({ Obj (7).v; }); trn ("gx", gx); \
    int h = gc ? ({ AW (8); }) : AW (9); trn ("h", h); \
    Obj o = gc ? ({ AWO (10); }) : Obj (11); trn ("o", o.v); \
  }
CORO (f4)
#undef BODY

// The same in a template.
template <typename T> task tmpl_c ()
{
  gx = 0;
  T a = (({ while (gx < 3) gx += co_await Aw{1}; }), (T) co_await Aw{2});
  trn ("a", a * 10 + gx);
  T q = ({ (T) co_await Aw{1} + Obj (2).v; }) + Obj (3).v; trn ("q", q);
  Obj o = ({ co_await ObjAw{4}; }); trn ("o", o.v);
  T u = (({ co_return; }), (T) co_await Aw{5}); trn ("u", u);
}
template <typename T> void tmpl_p ()
{
  gx = 0;
  T a = (({ while (gx < 3) gx += p_aw (1); }), (T) p_aw (2));
  trn ("a", a * 10 + gx);
  T q = ({ (T) p_aw (1) + Obj (2).v; }) + Obj (3).v; trn ("q", q);
  Obj o = ({ p_awo (4); }); trn ("o", o.v);
  T u = (({ do { tr ("ret"); return; } while (0); }), (T) p_aw (5));
  trn ("u", u);
}
#define tmpl_c tmpl_c<int>
#define tmpl_p tmpl_p<int>

int main ()
{
  for (sel = 0; sel <= 5; ++sel)
    CHECK (f1, 9);
  CHECK (f2, 17);
  CHECK (f3, 8);
  CHECK (f4, 10);
  CHECK (tmpl, 7);
  if (failures)
    abort ();
}
