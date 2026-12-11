// PR c++/100897
// The continuation of a symmetric transfer is tail called whenever
// possible.  When the tail call cannot be made, a normal call has to be
// emitted silently.  Here a call to setjmp in the coroutine body prevents
// it in f1, and on x86 an incoming stack boundary that is smaller than the
// preferred one makes the target reject the sibling call in f2.
// { dg-additional-options "-O0 -Wall -Wextra -fdump-tree-musttail-details" }
// { dg-additional-options "-mincoming-stack-boundary=3 -fdump-rtl-expand-details" { target i?86-*-* x86_64-*-* } }

#include <coroutine>
#include <csetjmp>

struct task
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

struct transfer
{
  std::coroutine_handle<> to;
  bool await_ready () { return false; }
  std::coroutine_handle<> await_suspend (std::coroutine_handle<>)
  { return to; }
  void await_resume () {}
};

std::jmp_buf jb;

task
f1 (std::coroutine_handle<> h)
{
  if (setjmp (jb))
    co_return;
  co_await transfer{h};
}

task
f2 (std::coroutine_handle<> h)
{
  co_await transfer{h};
}

// { dg-final { scan-tree-dump "Cannot tail-call: caller uses setjmp" "musttail" } }
// { dg-final { scan-rtl-dump "Cannot tail-call: target is not able to optimize the call into a sibling call" "expand" { target i?86-*-* x86_64-*-* } } }
