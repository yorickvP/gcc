// PR c++/115859
// { dg-do compile }
// { dg-additional-options "-finstrument-functions -finstrument-functions-exclude-function-list=coroutine_handle,suspend_never" }
// The actor and destroy functions of a coroutine with the
// no_instrument_function attribute are not instrumented either.

#include <coroutine>

struct task {
  struct promise_type {
    task get_return_object ();
    std::suspend_never initial_suspend ();
    std::suspend_never final_suspend () noexcept;
    void return_void ();
    void unhandled_exception ();
  };
};

__attribute__((no_instrument_function)) task
f ()
{
  co_await std::suspend_never {};
}

// { dg-final { scan-assembler-not "__cyg_profile_func_enter" } }
