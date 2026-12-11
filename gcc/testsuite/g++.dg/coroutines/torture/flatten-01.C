// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A value that the front end saves (a SAVE_EXPR) before a suspension and uses
// again after it has to be kept in the coroutine frame.
#include "flatten.h"
int garr1[2] = {10, 11}, garr2[2] = {20, 21};
bool gc = true;
int gi = 3;
task t ()
{
  int r;
  bool c = gc;
  r = (c ? garr1 : garr2)[co_await sus<>{1}];       tr ("A1|%d\n", r);
  r = 1 + (c ? garr1 : garr2)[co_await sus<>{1}];   tr ("A2|%d\n", r);
  r = gi << co_await sus<>{1};                      tr ("B|%d\n", r);
  co_return;
}
int main ()
{
  t (); drive ();
  return check ("<S1><R1>A1|11\n<S1><R1>A2|12\n<S1><R1>B|6\n");
}
