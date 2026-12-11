// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A default member initializer that refers to the object being initialized
// cannot be evaluated separately from the aggregate initializer.
#include "flatten.h"
struct N { N *self = this; int v; };
int use (const N &n) { tr ("[%s]", n.self == &n ? "ok" : "BAD"); return n.v; }
struct N3 { int a = 1; int b = a + 1; int c; };
int use3 (const N3 &n) { return n.a * 100 + n.b * 10 + n.c; }
task t ()
{
  int r;
  r = use (N{.v = co_await sus<>{1}});      tr ("|%d\n", r);
#ifdef ALSO_N3
  r = use3 (N3{.c = co_await sus<>{3}});    tr ("|%d\n", r);
#endif
  co_return;
}
int main ()
{
  t (); drive ();
#ifdef ALSO_N3
  return check ("<S1><R1>[ok]|1\n<S3><R3>|123\n");
#else
  return check ("<S1><R1>[ok]|1\n");
#endif
}
