// PR c++/122857
// { dg-do compile }
// initial_suspend is a data member that cannot be called.

#include <coroutine>

struct task;
struct promise {
  task get_return_object ();
  int initial_suspend;		// { dg-message "declared here" }
  std::suspend_never final_suspend () noexcept;
  void unhandled_exception ();
  void return_void ();
};
struct task { using promise_type = promise; };

task f () { co_return; }	// { dg-error "cannot be used as a function" }
