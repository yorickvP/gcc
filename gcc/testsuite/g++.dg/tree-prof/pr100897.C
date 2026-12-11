// PR c++/100897
// { dg-options "-O2 -std=c++20" }

// The continuation call of a symmetric transfer is a must tail call that
// may silently become a normal call, so the profile must not assume that
// it does not return.  Also check that profiling does not prevent the tail
// call.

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
  bool await_ready () noexcept { return false; }
  std::coroutine_handle<>
  await_suspend (std::coroutine_handle<> a) noexcept
  {
    check_stack ();
    h.promise ().continuation = a;
    return h;
  }
  void await_resume () noexcept {}
};

task inner () { co_return; }

task
outer (int n)
{
  for (int i = 0; i < n; ++i)
    co_await inner ();
}

int
main ()
{
  task t = outer (100000);
  t.h.resume ();
  if (!t.h.done ())
    std::abort ();
}
