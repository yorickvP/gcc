// { dg-do run }
// { dg-additional-options "-std=c++20" }
// The saved value of the left operand of a shift has to survive the
// suspensions in the right operand.
#include "flatten-fuzz.h"

Task coro(int p) {
  int x0 = p;   // 3
  int v = x0 << (co_await Aw<K_VOID, R_VOID>(1, 1), co_await Aw<K_VOID, R_INT>(2, 1));
  lg("v %d", v);   // expect 6
  co_return v;
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "ctor A#1 aw1 v=1\n"
  "aw1 ready 0\n"
  "aw1 suspend\n"
  "main resume 1\n"
  "aw1 resume v=1\n"
  "ctor A#2 aw2 v=1\n"
  "aw2 ready 0\n"
  "aw2 suspend\n"
  "main resume 2\n"
  "aw2 resume v=1\n"
  "dtor A#2 aw2\n"
  "dtor A#1 aw1\n"
  "v 6\n"
  "return 6\n"
  "final\n"
  "main done result=6\n"
  "end\n");
}
