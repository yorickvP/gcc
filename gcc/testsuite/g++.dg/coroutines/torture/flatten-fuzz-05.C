// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A conditional expression of class type, with an await in one arm, nested in
// another conditional: the temporaries are destroyed in the reverse of the
// order of their construction.
#include "flatten-fuzz.h"

Task coro(int p) {
  int v = p ? (p ? T(co_await Aw<K_TRUE, R_INT>(3, 6)) : T(1)).get() : 0;
  lg("v %d", v);
  // same thing as a for-condition (how the fuzzer found it)
  for (int i = 0; i < 1 && (p ? T(co_await Aw<K_TRUE, R_INT>(4, 7)) : T(1)).get(); ++i)
    lg("for %d", i);
  co_return 0;
}
int main() {
  run(-1);
  return check(
  "main resume 0\n"
  "ctor A#1 aw3 v=6\n"
  "aw3 ready 0\n"
  "aw3 suspend\n"
  "main resume 1\n"
  "aw3 resume v=6\n"
  "ctor T#2 v=6\n"
  "use T#2 v=6\n"
  "dtor T#2 v=6\n"
  "dtor A#1 aw3\n"
  "v 6\n"
  "ctor A#3 aw4 v=7\n"
  "aw4 ready 0\n"
  "aw4 suspend\n"
  "main resume 2\n"
  "aw4 resume v=7\n"
  "ctor T#4 v=7\n"
  "use T#4 v=7\n"
  "dtor T#4 v=7\n"
  "dtor A#3 aw4\n"
  "for 0\n"
  "return 0\n"
  "final\n"
  "main done result=0\n"
  "end\n");
}
