// PR c++/127202
// { dg-do run }
// Coroutine parameters named '_'.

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

int dtors;

struct S {
  int v;
  S (int v) : v (v) {}
  S (const S &o) : v (o.v) {}
  ~S () { dtors++; }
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
  _ += 1;
  co_await std::suspend_always {};
  result = _;
}

task
h (S _, int x)
{
  co_await std::suspend_always {};
  result = _.v + x;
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

  t = g (41);
  t.h.resume ();
  if (result != 42 || !t.h.done ())
    __builtin_abort ();
  t.h.destroy ();

  {
    S s (40);
    t = h (s, 3);
    t.h.resume ();
    if (result != 43 || !t.h.done ())
      __builtin_abort ();
    int d = dtors;
    t.h.destroy ();
    if (dtors != d + 1)
      __builtin_abort ();
  }
}
