// PR c++/122857
// { dg-do compile }
// Promise and awaiter members that are data members that cannot be called.

#include <coroutine>

struct task;
struct promise {
  task get_return_object ();
  std::suspend_never initial_suspend ();
  std::suspend_never final_suspend () noexcept;
  void unhandled_exception ();
  int return_value;		// { dg-message "declared here" }
  int yield_value;		// { dg-message "declared here" }
};
struct task { using promise_type = promise; };

task f () { co_return 1; }	// { dg-error "cannot be used as a function" }
task g () { co_yield 1; }	// { dg-error "cannot be used as a function" }

struct task2;
struct promise2 {
  int get_return_object;	// { dg-message "declared here" }
  std::suspend_never initial_suspend ();
  std::suspend_never final_suspend () noexcept;
  void unhandled_exception ();
  void return_void ();
};
struct task2 { using promise_type = promise2; };

task2 h () { co_return; }	// { dg-error "cannot be used as a function" }

struct task3;
struct promise3 {
  task3 get_return_object ();
  std::suspend_never initial_suspend ();
  std::suspend_never final_suspend () noexcept;
  void unhandled_exception ();
  int return_void;		// { dg-message "declared here" }
  int await_transform;		// { dg-message "declared here" }
};
struct task3 { using promise_type = promise3; };

task3 i () { co_await std::suspend_never {}; } // { dg-error "cannot be used as a function" }
task3 j () { co_return; }	// { dg-error "cannot be used as a function" }

struct task4;
struct promise4 {
  task4 get_return_object ();
  std::suspend_never initial_suspend ();
  std::suspend_never final_suspend () noexcept;
  void unhandled_exception ();
  void return_void ();
};
struct task4 { using promise_type = promise4; };

struct aw1 {
  int await_ready;		// { dg-message "declared here" }
  void await_suspend (std::coroutine_handle<>);
  void await_resume ();
};
struct aw2 {
  bool await_ready ();
  int await_suspend;		// { dg-message "declared here" }
  void await_resume ();
};
struct aw3 {
  bool await_ready ();
  void await_suspend (std::coroutine_handle<>);
  int await_resume;		// { dg-message "declared here" }
};

task4 k () { co_await aw1 {}; }	// { dg-error "cannot be used as a function" }
task4 l () { co_await aw2 {}; }	// { dg-error "cannot be used as a function" }
task4 m () { co_await aw3 {}; }	// { dg-error "cannot be used as a function" }
