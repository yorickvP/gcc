// { dg-do run }
// { dg-additional-options "-std=c++20" }
// The members of an aggregate that were initialized before a suspension are
// destroyed if a later initializer throws.
#include "flatten.h"
struct S { int a; S (int x) : a (x) { tr ("[S%d]", a); } ~S () { tr ("[~S%d]", a); } };
struct A3 { S x; S y; };
struct thr { bool await_ready () { return false; } void await_suspend (std::coroutine_handle<> h) { pending = h; tr ("<St>"); } int await_resume () { tr ("<Rt>"); throw 1; } };
task t () {
  try { A3 a{S (1), S (co_await thr{})}; } catch (int) { tr ("caught\n"); }
  co_return;
}
int main () { t (); drive (); return check ("[S1]<St><Rt>[~S1]caught\n"); }
