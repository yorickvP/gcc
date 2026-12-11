// PR c++/116987
// { dg-additional-options "-fsyntax-only" }
// A final_suspend () that returns a reference must still be checked for
// being non-throwing.

#include <coroutine>

struct task {
  struct promise_type {
    task get_return_object () noexcept { return {}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    promise_type &final_suspend () { return *this; } // NOTE: not noexcept
    // { dg-error {the expression 'task::promise_type::final_suspend' is required to be non-throwing} "" { target *-*-* } .-1 }
    bool await_ready () noexcept { return false; }
    void await_suspend (std::coroutine_handle<>) noexcept {}
    void await_resume () noexcept {}
    void return_void () noexcept {}
    void unhandled_exception () noexcept {}
  };
};

task
f ()
{
  co_return;
}
