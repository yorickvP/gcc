// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Reference bound to a conditional expression of class type with an await in
// one arm (so that the temporary in the selected arm has its lifetime
// extended).
#include "flatten-fuzz.h"

Task coro(int p) {
  {
    const T &tr = (p < 0) ? co_await Aw<K_VOID, R_T>(6, 1) : T(2);
    bind(tr);
  }
  co_return 0;
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "ctor T#1 v=2\n"
  "bind T#1\n"
  "dtor T#1 v=2\n"
  "return 0\n"
  "final\n"
  "main done result=0\n"
  "end\n");
}
