// PR c++/100897
// { dg-do compile { target c++20 } }
// { dg-additional-options "-fmodules" }
// { dg-module-cmi M }

// The continuation call of a symmetric transfer in the actor of an exported
// inline coroutine is a must tail call whose failure is not diagnosed.  That
// property has to survive streaming.

module;
#include <coroutine>
#include <csetjmp>
export module M;

export struct task
{
  struct promise_type
  {
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

export struct transfer
{
  std::coroutine_handle<> to;
  bool await_ready () { return false; }
  std::coroutine_handle<> await_suspend (std::coroutine_handle<>)
  { return to; }
  void await_resume () {}
};

export std::jmp_buf jb;

// The call to setjmp prevents the tail call.
export inline task
f1 (std::coroutine_handle<> h)
{
  if (setjmp (jb))
    co_return;
  co_await transfer{h};
}

export inline task
f2 (std::coroutine_handle<> h)
{
  co_await transfer{h};
}
