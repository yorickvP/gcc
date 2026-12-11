// PR c++/122857
// { dg-do compile }
// final_suspend is a data member that points to a function that is not
// noexcept.

#include <coroutine>

struct task;
struct promise {
  task get_return_object ();
  std::suspend_never initial_suspend ();
  std::suspend_never (*final_suspend) ();
  void unhandled_exception ();
  void return_void ();
};
struct task { using promise_type = promise; };

task f () { co_return; } // { dg-error "required to be non-throwing" }
