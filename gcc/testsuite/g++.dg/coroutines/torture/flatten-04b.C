// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Assignment from a conditional expression with an await in one arm, where the
// left-hand side contains a temporary: that must only be created once.
#include "flatten.h"
struct S { int a; S (int x) : a (x) { tr ("[S%d]", a); } ~S () { tr ("[~S%d]", a); } };
int arr[4];
int &at (const S &s) { tr ("[at%d]", s.a); return arr[s.a]; }
volatile bool yes = false;
task t () {
  at (S (1)) = yes ? co_await sus<>{2} : 3;
  tr ("|%d %d %d %d\n", arr[0], arr[1], arr[2], arr[3]);
  co_return;
}
int main (int argc, char **) { yes = argc > 1; t (); drive (); return check (yes ? "<S2><R2>[S1][at1][~S1]|0 2 0 0\n" : "[S1][at1][~S1]|0 3 0 0\n"); }
