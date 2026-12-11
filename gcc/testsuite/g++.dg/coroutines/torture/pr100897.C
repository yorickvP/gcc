// { dg-do run { target indirect_musttail } }
// PR c++/100897: symmetric transfer must not grow the stack, at any
// optimization level.  Exercise both an awaiter whose await_suspend returns
// the handle of another coroutine and a final awaiter that returns the
// continuation, many times over.  If the actor does not tail call the
// returned handle, every transfer leaves a frame behind; detect that from
// the stack address directly rather than waiting for the stack to overflow,
// so that a modest number of transfers is enough.

#include <coroutine>
#include <cstdlib>

static char *base_sp;

static void
check_stack ()
{
  char *sp = (char *) __builtin_frame_address (0);
  if (!base_sp)
    base_sp = sp;
  else if (sp + 65536 < base_sp || sp > base_sp + 65536)
    std::abort ();
}

struct task
{
  struct promise_type
  {
    std::coroutine_handle<> continuation;

    task get_return_object ()
    {
      return task{std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_always initial_suspend () noexcept { return {}; }
    struct final_awaiter
    {
      bool await_ready () noexcept { return false; }
      std::coroutine_handle<>
      await_suspend (std::coroutine_handle<promise_type> h) noexcept
      {
	check_stack ();
	if (h.promise ().continuation)
	  return h.promise ().continuation;
	return std::noop_coroutine ();
      }
      void await_resume () noexcept {}
    };
    final_awaiter final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { std::abort (); }
  };

  std::coroutine_handle<promise_type> h;

  explicit task (std::coroutine_handle<promise_type> h) : h (h) {}
  task (task &&o) : h (o.h) { o.h = nullptr; }
  ~task () { if (h) h.destroy (); }

  /* Awaiting a task starts it and resumes the awaiter when it finishes.  */
  bool await_ready () noexcept { return false; }
  std::coroutine_handle<>
  await_suspend (std::coroutine_handle<> awaiter) noexcept
  {
    check_stack ();
    h.promise ().continuation = awaiter;
    return h;
  }
  void await_resume () noexcept {}
};

/* Ping-pong between two coroutines.  */

static std::coroutine_handle<> peer[2];
static long transfers;

struct transfer_to
{
  int to;
  bool await_ready () noexcept { return false; }
  std::coroutine_handle<>
  await_suspend (std::coroutine_handle<>) noexcept
  {
    check_stack ();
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

/* The pattern from the PR: a loop awaiting short-lived child tasks.  */

static long inner_runs;

task
inner ()
{
  ++inner_runs;
  co_return;
}

task
outer (long n)
{
  for (long i = 0; i < n; ++i)
    co_await inner ();
}

int
main ()
{
  const long N = 20000;
  {
    task a = ping (0, N);
    task b = ping (1, N + 1);
    peer[0] = a.h;
    peer[1] = b.h;
    a.h.resume ();
    if (transfers != 2 * N || !a.h.done () || b.h.done ())
      std::abort ();
  }

  base_sp = 0;
  {
    task t = outer (N);
    t.h.resume ();
    if (inner_runs != N || !t.h.done ())
      std::abort ();
  }
}
