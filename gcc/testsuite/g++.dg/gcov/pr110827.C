// PR gcov-profile/110827
// { dg-options "-fprofile-arcs -ftest-coverage -std=c++20" }
// { dg-do run }
// The body of a coroutine is in its actor function, which is artificial,
// but gcov must not ignore it.

#include <coroutine>

int n;

void __attribute__((noinline))
empty ()
{
  asm ("");
}

struct task {
  struct promise_type {
    task get_return_object () { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () {}
    void return_void () noexcept {}
  };
  std::coroutine_handle<promise_type> h;
};

task
bar (int k)
{
  empty ();				/* count(1) */
  for (int i = 0; i < k; ++i)		/* count(4) */
    {
      co_await std::suspend_always {};
      n++;				/* count(3) */
    }
  co_return;				/* count(1) */
}

int
main ()
{
  task t = bar (3);
  while (!t.h.done ())
    t.h.resume ();
  t.h.destroy ();
  return n != 3;
}

// Only look at the actor; the ramp and destroy functions that start at the
// same line would be shown as separate function groups, where the lines of
// the body have no counts.
// { dg-final { run-gcov { --include=actor pr110827.C } } }
