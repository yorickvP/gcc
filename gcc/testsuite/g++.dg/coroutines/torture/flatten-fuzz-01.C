// { dg-do run }
// { dg-additional-options "-std=c++20" }
// The evaluation of another operand must not be interleaved with the parts of
// an await expression (the order of the operands themselves is unspecified).
#include "flatten-fuzz.h"

Task coro(int p) {
  // (a) call arguments
  int v = f2(3, co_await Aw<K_VOID, R_INT>(4, 8), f(6, 4));
  lg("v %d", v);
  // (b) operand of ^ in a discarded-value expression
  (void)(co_await Aw<K_RDY, R_INT>(12, 1) ^ ((f(11, 9) < 1) || 9));
  co_return 0;
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "ctor A#1 aw4 v=8\n"
  "aw4 ready 0\n"
  "aw4 suspend\n"
  "main resume 1\n"
  "aw4 resume v=8\n"
  "f6 4\n"
  "f3 8 5\n"
  "dtor A#1 aw4\n"
  "v 3\n"
  "ctor A#2 aw12 v=1\n"
  "aw12 ready 1\n"
  "aw12 resume v=1\n"
  "f11 9\n"
  "dtor A#2 aw12\n"
  "return 0\n"
  "final\n"
  "main done result=0\n"
  "end\n");
}
