// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Destroying the coroutine while it is suspended in the middle of the
// initializer of an aggregate.
#include "flatten-fuzz.h"

Task coro(int p) {
  P pv{tv(T(15)), co_await Aw<K_VOID, R_INT>(6, 1)};   // main destroys the coroutine here
  co_await Aw<K_VOID, R_INT>(7, 1);
  co_return 0;
}
int main() {
  run(1);
  return check(
  "main resume 0\n"
  "ctor T#1 v=15\n"
  "use T#1 v=15\n"
  "ctor A#2 aw6 v=1\n"
  "aw6 ready 0\n"
  "aw6 suspend\n"
  "main destroy\n"
  "dtor A#2 aw6\n"
  "dtor T#1 v=15\n"
  "end\n");
}
