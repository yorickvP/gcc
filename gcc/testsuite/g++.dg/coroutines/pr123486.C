// PR c++/123486
// { dg-do compile }
// A coroutine parameter of incomplete type must not ICE.

#include <coroutine>

struct task {
  struct promise_type {
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    task get_return_object () { return {}; }
    void unhandled_exception () {}
    void return_void () {}
  };
};

union ufloat;

task
coroutine_func (ufloat h) // { dg-error "incomplete type" }
{
  co_return;
}

task
coroutine_func2 (int a, ufloat h, int b) // { dg-error "incomplete type" }
{
  co_await std::suspend_never {};
  co_return;
}
