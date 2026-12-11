// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A conditional expression of bit-field type with an await in one arm, as the
// operand of co_return or co_yield.
#include "flatten-fuzz.h"

Task coro(int p) {   // p == 3
  BF bf{3, -4};     // struct BF { int a : 5; int b : 6; };
  int x0 = 1;
  co_return p ? (x0 += co_await Aw<K_FALSE, R_INT>(10, 5)) : (bf.a -= x0);
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "ctor A#1 aw10 v=5\n"
  "aw10 ready 0\n"
  "aw10 suspend\n"
  "aw10 resume v=5\n"
  "return 6\n"
  "dtor A#1 aw10\n"
  "final\n"
  "main done result=6\n"
  "end\n");
}
