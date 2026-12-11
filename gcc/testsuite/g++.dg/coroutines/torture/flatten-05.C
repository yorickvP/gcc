// { dg-do run }
// { dg-additional-options "-std=c++20" }
// co_await applied to a conditional expression that is an lvalue has to use
// the selected object as the awaiter (not a copy of it).
#include "flatten.h"
sus<> arr[4] = {{10}, {11}, {12}, {13}};
task t () {
  int i = 0, r;
  r = co_await (i++ ? arr[1] : arr[3]); tr ("|%d %d\n", r, i);
  co_return;
}
int main () { t (); drive (); return check ("<S13><R13>|13 1\n"); }
