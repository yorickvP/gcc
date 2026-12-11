// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Cleanups that only run on exceptions (freeing the storage for a
// new-expression, destroying the elements of a partly-constructed array) must
// still run when an await expression in the initializer throws.
#include "flatten.h"
#include <new>
#include <initializer_list>
struct S { int a; S (int x) : a (x) { tr ("[S%d]", a); } ~S () { tr ("[~S%d]", a); } };
static bool counting;
void *operator new (std::size_t n) { if (counting) tr ("[new]"); return malloc (n); }
void operator delete (void *p) noexcept { if (counting) tr ("[del]"); free (p); }
void operator delete (void *p, std::size_t) noexcept { if (counting) tr ("[del]"); free (p); }
struct thr
{
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<> h) { pending = h; tr ("<St>"); }
  int await_resume () { tr ("<Rt>"); throw 1; }
};
int use_il (std::initializer_list<S> l) { return 0; }
task t ()
{
  counting = true;
  try { S *p = new S (co_await thr{}); tr ("%p", (void *) p); }
  catch (int) { tr ("caught\n"); }
  counting = false;
  try { use_il ({S (1), S (co_await thr{})}); }
  catch (int) { tr ("caught\n"); }
  co_return;
}
int main ()
{
  t (); drive ();
  return check ("[new]<St><Rt>[del]caught\n[S1]<St><Rt>[~S1]caught\n");
}
