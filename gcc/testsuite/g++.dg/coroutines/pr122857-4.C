// PR c++/122857
// { dg-do compile }
// final_suspend is a data member that cannot be called.

#include <coroutine>

struct task;
struct promise {
  task get_return_object ();
  std::suspend_never initial_suspend ();
  int final_suspend;		// { dg-message "declared here" }
  void unhandled_exception ();
  void return_void ();
};
struct task { using promise_type = promise; };

task f () { co_return; }	// { dg-error "cannot be used as a function" }
