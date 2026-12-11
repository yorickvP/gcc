// { dg-do run }
// { dg-additional-options "-Wno-ignored-qualifiers" }
// A call to a function that is declared to return a cv-qualified non-class
// type is a prvalue of the unqualified type, so these are valid return
// types for await_suspend.

#include <coroutine>

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () {}
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

static int suspends;

struct aw_bool
{
  bool suspend;
  bool await_ready () { return false; }
  const bool await_suspend (std::coroutine_handle<>)
  {
    ++suspends;
    return suspend;
  }
  int await_resume () { return 1; }
};

struct aw_void
{
  bool await_ready () { return false; }
  const void await_suspend (std::coroutine_handle<>) { ++suspends; }
  int await_resume () { return 10; }
};

static int sum;

task
coro ()
{
  sum += co_await aw_bool{false};
  sum += co_await aw_bool{true};
  sum += co_await aw_void{};
  sum += 100;
}

int
main ()
{
  task t = coro ();
  if (sum != 1 || suspends != 2 || t.h.done ())
    __builtin_abort ();
  t.h.resume ();
  if (sum != 2 || suspends != 3 || t.h.done ())
    __builtin_abort ();
  t.h.resume ();
  if (sum != 112 || !t.h.done ())
    __builtin_abort ();
  t.h.destroy ();
}
