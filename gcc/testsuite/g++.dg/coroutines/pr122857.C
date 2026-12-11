// PR c++/122857
// { dg-do compile }
// The promise's return_value is a data member that cannot be called.

#include <coroutine>

struct Task;

struct promise_type {
  int return_value;		// { dg-message "declared here" }
  Task get_return_object ();
  std::suspend_always initial_suspend () { return {}; }
  std::suspend_never final_suspend () noexcept { return {}; }
  void unhandled_exception () {}
};

struct Task {
  using promise_type = ::promise_type;
};

Task
foo (int *a)
{
  for (int i = 0; i < 5; ++i)
    a[i] = i * 2;
  co_return 42; // { dg-error "cannot be used as a function" }
}
