// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Assignment to the result of an await expression from a conditional
// expression that has an await in one arm.
#include "flatten-fuzz.h"

Task coro(int p) {   // p == 3
  int x2 = 5;
  (co_await Aw<K_RDY, R_REF>(1, &x2)) = (!p ? 1 : co_await Aw<K_RDY, R_INT>(4, 0));
  lg("x2 %d", x2);
  co_return 0;
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "ctor A#1 aw4 v=0\n"
  "aw4 ready 1\n"
  "aw4 resume v=0\n"
  "ctor A#2 aw1 ref=5\n"
  "aw1 ready 1\n"
  "aw1 resume v=5\n"
  "dtor A#2 aw1\n"
  "dtor A#1 aw4\n"
  "x2 0\n"
  "return 0\n"
  "final\n"
  "main done result=0\n"
  "end\n");
}
