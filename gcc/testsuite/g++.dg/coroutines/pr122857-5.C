// PR c++/122857
// { dg-do compile }
// The final awaiter's members are data members that point to functions, so
// we need to check the calls themselves for being non-throwing.

#include <coroutine>

struct final_aw {
  bool await_ready () noexcept { return true; }
  void (*await_suspend) (std::coroutine_handle<>) noexcept;
  void (*await_resume) ();
};

struct task;
struct promise {
  task get_return_object ();
  std::suspend_never initial_suspend ();
  final_aw final_suspend () noexcept;
  void unhandled_exception ();
  void return_void ();
};
struct task { using promise_type = promise; };

task f () { co_return; } // { dg-error "required to be non-throwing" }
