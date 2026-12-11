// PR c++/100897
// { dg-do compile { target { { i?86-*-linux* x86_64-*-linux* } && lp64 } } }
// { dg-additional-options "-fsanitize=thread -fdump-tree-optimized" }
// { dg-skip-if "" { *-*-* } { "-flto" } { "" } }

// With -fsanitize=thread, __tsan_func_exit follows the continuation call of
// a symmetric transfer.  For must tail calls, tree-tailcall moves it before
// the call, which is only correct if the call does become a tail call.  The
// continuation call can silently fall back to a normal call (for instance
// if the target refuses the sibling call when expanding it), so it must not
// be treated that way; it then remains a normal call.

#include <coroutine>

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_always initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
  std::coroutine_handle<promise_type> h;
};

extern std::coroutine_handle<> peer[2];

struct transfer_to
{
  int to;
  bool await_ready () noexcept { return false; }
  std::coroutine_handle<> await_suspend (std::coroutine_handle<>) noexcept
  {
    return peer[to];
  }
  void await_resume () noexcept {}
};

extern long transfers;

task
ping (int self, long n)
{
  for (long i = 0; i < n; ++i)
    {
      ++transfers;
      co_await transfer_to{1 - self};
    }
}

// { dg-final { scan-tree-dump-not "must tail call" "optimized" } }
