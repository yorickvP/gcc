// PR c++/127320
// { dg-do run }
// { dg-require-effective-target pthread }
// { dg-additional-options "-pthread" }
// { dg-skip-if "requires hosted libstdc++ for thread" { ! hostedlib } }

// A coroutine publishes its handle from await_suspend, and another thread
// resumes or destroys it, while the ramp may still be returning.  The ramp
// and the other thread must not race on the coroutine state; this used to
// leak or double-free frames (now and then).

#include <atomic>
#include <coroutine>
#include <cstdlib>
#include <thread>

static std::atomic<void *> slot{nullptr};
static std::atomic<unsigned long> completed{0};
static std::atomic<bool> stop{false};
static std::atomic<unsigned long> allocs{0}, frees{0};

struct fire_and_forget
{
  struct promise_type
  {
    static void *operator new (std::size_t n)
    {
      allocs.fetch_add (1, std::memory_order_relaxed);
      return std::malloc (n);
    }
    static void operator delete (void *p, std::size_t) noexcept
    {
      frees.fetch_add (1, std::memory_order_relaxed);
      std::free (p);
    }
    fire_and_forget get_return_object () noexcept { return {}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () noexcept {}
    void unhandled_exception () noexcept { std::abort (); }
  };
};

struct publish
{
  bool await_ready () const noexcept { return false; }
  void await_suspend (std::coroutine_handle<> h) const noexcept
  {
    slot.store (h.address (), std::memory_order_release);
  }
  void await_resume () const noexcept {}
};

fire_and_forget
coro ()
{
  co_await publish{};
}

static void
worker (bool destroy)
{
  unsigned long done = 0;
  for (;;)
    {
      void *a = slot.exchange (nullptr, std::memory_order_acquire);
      if (!a)
	{
	  if (stop.load (std::memory_order_acquire))
	    return;
	  std::this_thread::yield ();
	  continue;
	}
      if (destroy)
	std::coroutine_handle<>::from_address (a).destroy ();
      else
	std::coroutine_handle<>::from_address (a).resume ();
      completed.store (++done, std::memory_order_release);
    }
}

static void
run (bool destroy, unsigned long n)
{
  stop = false;
  completed = 0;
  std::thread w (worker, destroy);
  for (unsigned long i = 0; i < n; ++i)
    {
      coro ();
      while (completed.load (std::memory_order_acquire) < i + 1)
	std::this_thread::yield ();
    }
  stop.store (true, std::memory_order_release);
  w.join ();
  if (allocs.load () != frees.load ())
    std::abort ();
}

int
main ()
{
  run (false, 500000);
  run (true, 500000);
}
