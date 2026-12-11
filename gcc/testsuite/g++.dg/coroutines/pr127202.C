// PR c++/127202
// { dg-do run }
// Coroutine parameters named '_', also together with a name-independent
// local variable '_' in C++26.

#include <coroutine>

struct task {
  struct promise_type {
    task get_return_object () {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { __builtin_abort (); }
  };
  std::coroutine_handle<promise_type> h;
};

int result;

task
f (int &_)
{
  _ = 1;
  co_await std::suspend_always {};
  _ += 1;
}

task
g (int _)
{
  co_await std::suspend_always {};
  result = _;
#if __cplusplus > 202302L
  int _ = 5;  // A name-independent declaration.
  co_await std::suspend_always {};
  result += 1;
#endif
}

int
main ()
{
  int i = 0;
  task t = f (i);
  if (i != 1)
    __builtin_abort ();
  t.h.resume ();
  if (i != 2 || !t.h.done ())
    __builtin_abort ();
  t.h.destroy ();

  t = g (7);
  t.h.resume ();
  if (result != 7)
    __builtin_abort ();
#if __cplusplus > 202302L
  t.h.resume ();
  if (result != 8)
    __builtin_abort ();
#endif
  if (!t.h.done ())
    __builtin_abort ();
  t.h.destroy ();
}
