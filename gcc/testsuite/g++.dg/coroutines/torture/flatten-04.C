// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Assignment from a conditional expression with an await in one arm, where the
// left-hand side also contains an await: that must only be evaluated once.
#include "flatten.h"
int arr[4];
volatile bool yes = false;
task t ()
{
  arr[co_await sus<>{1}] = yes ? co_await sus<>{2} : 3;
  tr ("|%d %d %d %d\n", arr[0], arr[1], arr[2], arr[3]);
  co_return;
}
int main (int argc, char **)
{
  yes = argc > 1;
  t (); drive ();
  return check (yes ? "<S2><R2><S1><R1>|0 2 0 0\n" : "<S1><R1>|0 3 0 0\n");
}
