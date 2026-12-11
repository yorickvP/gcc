// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A conditional expression that is folded to a short-circuit one with a
// non-boolean type, where the statement needs to be flattened.
#include "flatten.h"
#include <initializer_list>
volatile int z = 0, one = 1;
__attribute__((noinline)) int f (int x) { tr ("f%d", x); return x; }
__attribute__((noinline)) int isum (std::initializer_list<int> l)
{ int s = 0; for (int v : l) s += v; tr ("i%d", s); return s; }
task t () {
  int a = (co_await sus<>{40} >> ((f (z) ? 1 : (6 != isum ({9, f (3)}))) & 3));
  int b = (co_await sus<>{41} >> ((f (one) ? 1 : (6 != isum ({9, f (4)}))) & 3));
  int c = (co_await sus<>{42} >> ((f (one) ? (6 == isum ({2, f (4)})) : 0) & 3));
  int d = (co_await sus<>{43} >> ((f (z) ? (6 == isum ({2, f (5)})) : 0) & 3));
  tr ("|%d %d %d %d\n", a, b, c, d);
  co_return;
}
int main ()
{
  t ();
  drive ();
  return check ("<S40><R40>f0f3i12<S41><R41>f1<S42><R42>f1f4i6<S43><R43>f0"
		"|20 20 21 43\n");
}
