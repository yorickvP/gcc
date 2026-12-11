// { dg-do run }
// { dg-additional-options "-std=c++20" }
// An operand that has a trivially-copyable class type, or a pointer to member
// function type, and is evaluated before a later await expression.
#include "flatten.h"
struct P { int a; };                     // trivially copyable, passed by value
P mk (int x) { return P{x}; }
int use (P p, int y) { return p.a * 100 + y; }
struct M { int g (int x) { return x; } };
using PMF = int (M::*) (int);
int usepmf (PMF, int y) { return 100 + y; }
P gp;
#ifndef V
#define V 2
#endif
task t ()
{
  int r = 0;
#if V == 1
  r = use (mk (co_await sus<>{1}), co_await sus<>{2});
#elif V == 2
  r = use (co_await sus<P>{P{1}}, co_await sus<>{2});
#elif V == 3
  r = use ((gp = co_await sus<P>{P{1}}), co_await sus<>{2});
#elif V == 4
  r = usepmf (co_await sus<PMF>{&M::g}, co_await sus<>{2});
#endif
  tr ("|%d\n", r);
  co_return;
}
int main ()
{
  t (); drive ();
  return check (V == 1 ? "<S1><R1><S2><R2>|102\n" : "<S0><R0><S2><R2>|102\n");
}
