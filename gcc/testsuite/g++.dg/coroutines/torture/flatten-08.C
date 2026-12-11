// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A conditional expression where the arms are bit-fields and one of them
// contains an await.
#include "flatten.h"
#ifndef V
#define V 1
#endif
struct BF { int a : 4; int b : 4; } gbf{1, 2};
volatile bool no = false;
int use (int x) { return x; }
task t () {
  int r = 0;
#if V == 1
  r = no ? gbf.a : (co_await sus<>{1}, gbf.b);
#elif V == 2
  r = 1 + (no ? gbf.a : (co_await sus<>{1}, gbf.b));
#elif V == 3
  r = use (no ? gbf.a : (co_await sus<>{1}, gbf.b));
#elif V == 4
  long l = no ? gbf.a : (co_await sus<>{1}, gbf.b); r = l;
#endif
  tr ("|%d\n", r);
  co_return;
}
int main () { t (); drive (); return check (V == 2 ? "<S1><R1>|3\n" : "<S1><R1>|2\n"); }
