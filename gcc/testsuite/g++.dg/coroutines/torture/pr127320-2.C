// PR c++/127320
// { dg-do run }

// The ramp hands the responsibility for the coroutine state over to the
// coroutine body when the coroutine suspends; if the coroutine is resumed
// immediately (await_suspend returns false or exits via an exception), the
// ramp takes it back.  Check that the promise stays live until the return
// object has been initialized if the coroutine then completes in the call
// from the ramp, and that the state is destroyed exactly once, and not
// accessed after that, in all these cases.

#include <coroutine>

static unsigned char *storage;
static const __SIZE_TYPE__ storage_size = 1024;
static bool in_use;
static __SIZE_TYPE__ frame_size;
static int allocs, frees, promise_live, parm_live;

/* Whether the promise must be live when the return object is
   initialized, and which value it should hold then.  */
static bool promise_expected;
static int expected_value;

struct X {};

struct task
{
  struct promise_type;
  struct gro
  {
    promise_type *p;
    operator task ();
  };

  struct promise_type
  {
    int value = 0;

    promise_type () { ++promise_live; }
    ~promise_type () { --promise_live; value = -1; }

    static void *operator new (__SIZE_TYPE__ n)
    {
      if (in_use || n > storage_size)
	__builtin_abort ();
      in_use = true;
      frame_size = n;
      ++allocs;
      return storage;
    }
    static void operator delete (void *p, __SIZE_TYPE__ n)
    {
      if (p != storage || !in_use || n != frame_size)
	__builtin_abort ();
      in_use = false;
      ++frees;
      __builtin_memset (storage, 0xa5, n);
    }

    gro get_return_object () { return {this}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_value (int v) { value = v; }
    void unhandled_exception () { value = 43; }
  };
};

task::gro::operator task ()
{
  if (promise_expected && (promise_live != 1 || p->value != expected_value))
    __builtin_abort ();
  return {};
}

struct parm
{
  bool copy = false;
  parm () {}
  parm (const parm &) : copy (true) { ++parm_live; }
  ~parm () { if (copy) --parm_live; }
};

struct resume_now
{
  bool await_ready () noexcept { return false; }
  bool await_suspend (std::coroutine_handle<>) noexcept { return false; }
  void await_resume () noexcept {}
};

struct throw_from_suspend
{
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) { throw X{}; }
  void await_resume () {}
};

/* Resume the coroutine from within await_suspend; it runs to completion
   (and so is destroyed) before await_suspend returns.  */

struct resume_inside
{
  bool await_ready () noexcept { return false; }
  void await_suspend (std::coroutine_handle<> h) { h.resume (); }
  void await_resume () noexcept {}
};

task
c_false (parm)
{
  co_await resume_now{};
  co_return 42;
}

task
c_throw_caught (parm)
{
  try
    {
      co_await throw_from_suspend{};
    }
  catch (X)
    {
      co_return 42;
    }
  co_return 0;
}

task
c_throw_uncaught (parm)
{
  co_await throw_from_suspend{};
  co_return 0;
}

task
c_resume_inside (parm)
{
  co_await resume_inside{};
  co_return 42;
}

/* An exception from the initial await_suspend propagates to the caller
   of the coroutine, after the state is destroyed.  */

struct task2 : task
{
  task2 (task) {}
  struct promise_type : task::promise_type
  {
    throw_from_suspend initial_suspend () { return {}; }
    task2 get_return_object () { return task{}; }
  };
};

task2
c_initial_throw (parm)
{
  co_return 0;
}

template <typename F>
void
check (F f, bool expect_promise, int value)
{
  promise_expected = expect_promise;
  expected_value = value;
  int old_allocs = allocs;
  f ();
  if (allocs != old_allocs + 1 || frees != allocs || in_use
      || promise_live != 0 || parm_live != 0)
    __builtin_abort ();
  /* The state must not have been written to after it was freed.  */
  for (__SIZE_TYPE__ i = 0; i < frame_size; i++)
    if (storage[i] != 0xa5)
      __builtin_abort ();
}

int
main ()
{
  storage = static_cast<unsigned char *> (::operator new (storage_size));
  check ([] { c_false (parm{}); }, true, 42);
  check ([] { c_throw_caught (parm{}); }, true, 42);
  check ([] { c_throw_uncaught (parm{}); }, true, 43);
  /* Here the coroutine was suspended, and completed when it was resumed
     from await_suspend, so the promise has been destroyed already.  */
  check ([] { c_resume_inside (parm{}); }, false, 0);
  check ([]
	 {
	   try
	     {
	       c_initial_throw (parm{});
	       __builtin_abort ();
	     }
	   catch (X)
	     {
	     }
	 }, false, 0);
}
