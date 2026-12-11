// { dg-do run }
// { dg-additional-options "-std=c++20" }
// co_await applied to a conditional expression that is an lvalue, where the
// condition contains another await expression.
#include "flatten-fuzz.h"

Task coro(int p) {
  Aw<K_VOID, R_INT> la(90, 7), lb(91, 8);
  int v = (co_await (co_await Aw<K_TRUE, R_INT>(9, 4) ? la : lb)) & 1;
  lg("v %d", v);
  co_return 0;
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "ctor A#1 aw90 v=7\n"
  "ctor A#2 aw91 v=8\n"
  "ctor A#3 aw9 v=4\n"
  "aw9 ready 0\n"
  "aw9 suspend\n"
  "main resume 1\n"
  "aw9 resume v=4\n"
  "aw90 ready 0\n"
  "aw90 suspend\n"
  "main resume 2\n"
  "aw90 resume v=7\n"
  "dtor A#3 aw9\n"
  "v 1\n"
  "return 0\n"
  "dtor A#2 aw91\n"
  "dtor A#1 aw90\n"
  "final\n"
  "main done result=0\n"
  "end\n");
}
