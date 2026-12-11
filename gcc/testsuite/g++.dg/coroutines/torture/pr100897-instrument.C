// { dg-do run }
// { dg-additional-options "-finstrument-functions" }
// PR c++/100897: with -finstrument-functions, the continuation of a
// symmetric transfer cannot be tail called, because the function exit
// hook has to run after it.  Make sure that it is then emitted as a normal
// call, and that the exit hook is not lost.

#include <coroutine>
#include <cstdlib>

static int depth;

extern "C" {
__attribute__((no_instrument_function)) void
__cyg_profile_func_enter (void *, void *)
{
  ++depth;
}

__attribute__((no_instrument_function)) void
__cyg_profile_func_exit (void *, void *)
{
  --depth;
}
}

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return task{std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_always initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { std::abort (); }
  };

  std::coroutine_handle<promise_type> h;
};

static std::coroutine_handle<> peer[2];
static long transfers;

struct transfer_to
{
  int to;
  bool await_ready () noexcept { return false; }
  std::coroutine_handle<>
  await_suspend (std::coroutine_handle<>) noexcept
  {
    return peer[to];
  }
  void await_resume () noexcept {}
};

task
ping (int self, long n)
{
  for (long i = 0; i < n; ++i)
    {
      ++transfers;
      co_await transfer_to{1 - self};
    }
}

int
main ()
{
  const long N = 1000;
  task a = ping (0, N);
  task b = ping (1, N + 1);
  peer[0] = a.h;
  peer[1] = b.h;
  int d = depth;
  a.h.resume ();
  if (transfers != 2 * N || !a.h.done () || depth != d)
    std::abort ();
  a.h.destroy ();
  b.h.destroy ();
}
