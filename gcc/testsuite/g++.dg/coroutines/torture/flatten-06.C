// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// A statement expression that does not contain an await is evaluated as a
// unit: its temporaries are destroyed at the end of the statement that they
// belong to, in the scope of the variables that it declares.
#include "flatten.h"
#ifndef V
#define V 1
#endif
struct S { int a; S (int x) : a (x) { tr ("[S%d]", a); } ~S () { tr ("[~S%d]", a); } };
int use (int a, int b) { return a * 100 + b; }
task t () {
  int r;
#if V == 1
  r = use (({ int k = 3; S (k).a; }), co_await sus<>{7}); tr ("|%d\n", r);
#elif V == 2
  r = use (({ S (3).a; }), co_await sus<>{7}); tr ("|%d\n", r);
#elif V == 3
  r = use (({ int k = 3; k; }), co_await sus<>{7}); tr ("|%d\n", r);
#elif V == 4
  r = use (co_await sus<>{7}, ({ int k = 3; S (k).a; })); tr ("|%d\n", r);
#endif
  co_return;
}
int main () { t (); drive (); return check (nullptr); }
