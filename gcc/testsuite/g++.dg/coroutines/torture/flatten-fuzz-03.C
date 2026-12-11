// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Compound assignment and shifts where the front end saves the value of an
// operand that contains an await, or a conditional with an await in one arm.
#include "flatten-fuzz.h"

Task coro(int p) {   // p == 3
  int x0 = 1, x2 = 2;
  // (a) compound assignment through a pointer conditional: the else-arm's
  //     awaiter must not even be constructed
  *(p ? &x0 : co_await AwP<K_VOID>(4, &x2)) += 1;
  lg("x %d %d", x0, x2);
  // (b) shift whose left operand has an untaken await
  int v = (p ? 1 : co_await Aw<K_RDY, R_INT>(3, 6)) << f(1, 1);
  lg("v %d", v);
  // (c) awaits in the left operand of a shift are not indivisible
  int w = (co_await Aw<K_VOID, R_VOID>(5, 6), co_await Aw<K_VOID, R_INT>(6, 1)) << co_await Aw<K_RDY, R_INT>(7, 0);
  lg("w %d", w);
  // (d) compound assignment to a pointer subscript: E1 must be evaluated before E2
  int arr[4] = {1, 2, 3, 4};
  parr(3, arr)[co_await Aw<K_VOID, R_INT>(8, 1)] += 5;
  lg("arr %d", arr[1]);
  co_return v;
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "x 2 2\n"
  "f1 1\n"
  "v 4\n"
  "ctor A#1 aw5 v=6\n"
  "aw5 ready 0\n"
  "aw5 suspend\n"
  "main resume 1\n"
  "aw5 resume v=6\n"
  "ctor A#2 aw6 v=1\n"
  "aw6 ready 0\n"
  "aw6 suspend\n"
  "main resume 2\n"
  "aw6 resume v=1\n"
  "ctor A#3 aw7 v=0\n"
  "aw7 ready 1\n"
  "aw7 resume v=0\n"
  "dtor A#3 aw7\n"
  "dtor A#2 aw6\n"
  "dtor A#1 aw5\n"
  "w 1\n"
  "parr3\n"
  "ctor A#4 aw8 v=1\n"
  "aw8 ready 0\n"
  "aw8 suspend\n"
  "main resume 3\n"
  "aw8 resume v=1\n"
  "dtor A#4 aw8\n"
  "arr 7\n"
  "return 4\n"
  "final\n"
  "main done result=4\n"
  "end\n");
}
