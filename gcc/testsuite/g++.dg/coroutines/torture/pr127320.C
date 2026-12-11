// PR c++/127320
// { dg-do run }

// Once a coroutine has suspended, its handle may have been published by
// await_suspend and the coroutine may be resumed or destroyed by another
// thread while the ramp is still returning.  Therefore the ramp must not
// keep any claim on the coroutine state after the first suspension: if the
// other thread runs the coroutine to completion (or destroys it), the state
// has to be destroyed right then, and the ramp must not access it
// afterwards.  Here the "other thread" runs from the conversion operator or
// the destructor of the get_return_object result, which execute in the
// ramp after the coroutine has suspended; this makes the interleaving
// deterministic.

#include <coroutine>

static unsigned char *storage;
static const __SIZE_TYPE__ storage_size = 1024;
static bool in_use;
static __SIZE_TYPE__ frame_size;
static int allocs, frees, promise_live, parm_live;

static std::coroutine_handle<> published;
enum action_kind { RESUME, DESTROY };
static action_kind action;
enum hook_kind { IN_CONVERSION, IN_GRO_DTOR };
static hook_kind hook;

/* Awaiters that publish the handle in their various flavours.  */

struct publish_void
{
  bool await_ready () noexcept { return false; }
  void await_suspend (std::coroutine_handle<> h) noexcept { published = h; }
  void await_resume () noexcept {}
};

struct publish_bool
{
  bool await_ready () noexcept { return false; }
  bool await_suspend (std::coroutine_handle<> h) noexcept
  {
    published = h;
    return true;
  }
  void await_resume () noexcept {}
};

struct publish_handle
{
  bool await_ready () noexcept { return false; }
  std::coroutine_handle<> await_suspend (std::coroutine_handle<> h) noexcept
  {
    published = h;
    return std::noop_coroutine ();
  }
  void await_resume () noexcept {}
};

/* Simulate another thread that picked up the published handle.  */

static void
other_thread ()
{
  if (!published)
    __builtin_abort ();
  std::coroutine_handle<> h = published;
  published = nullptr;
  int before = frees;
  if (action == RESUME)
    h.resume ();
  else
    h.destroy ();
  /* The coroutine flowed off its end (or was destroyed) after having
     suspended, so its state must be gone now.  */
  if (frees != before + 1 || promise_live != 0 || parm_live != 0)
    __builtin_abort ();
}

template <typename Initial>
struct task
{
  struct gro
  {
    bool live = true;
    gro () = default;
    gro (const gro &) = delete;
    ~gro ()
    {
      if (live && hook == IN_GRO_DTOR)
	other_thread ();
    }
    operator task ()
    {
      if (hook == IN_CONVERSION)
	other_thread ();
      return {};
    }
  };

  struct promise_type
  {
    promise_type () { ++promise_live; }
    ~promise_type () { --promise_live; }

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
      /* Poison the storage, so that we can see later writes to it.  */
      __builtin_memset (storage, 0xa5, n);
    }

    gro get_return_object () { return {}; }
    Initial initial_suspend () noexcept { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { __builtin_abort (); }
  };
};

/* Count the copies of parameters, which live in the coroutine state.  */

struct parm
{
  bool copy = false;
  parm () {}
  parm (const parm &) : copy (true) { ++parm_live; }
  ~parm () { if (copy) --parm_live; }
};

typedef task<std::suspend_never> eager;

eager
c_void ()
{
  co_await publish_void{};
}

eager
c_bool (parm)
{
  co_await publish_bool{};
}

eager
c_handle ()
{
  co_await publish_handle{};
}

/* Publish from the initial suspend.  */

task<publish_void>
c_initial (parm)
{
  co_return;
}

template <typename F>
void
check (F f)
{
  for (int h = IN_CONVERSION; h <= IN_GRO_DTOR; h++)
    for (int a = RESUME; a <= DESTROY; a++)
      {
	hook = hook_kind (h);
	action = action_kind (a);
	int old_allocs = allocs;
	f ();
	if (allocs != old_allocs + 1 || frees != allocs || in_use
	    || published || promise_live != 0 || parm_live != 0)
	  __builtin_abort ();
	/* The ramp must not have written to the state after it was freed.  */
	for (__SIZE_TYPE__ i = 0; i < frame_size; i++)
	  if (storage[i] != 0xa5)
	    __builtin_abort ();
      }
}

int
main ()
{
  storage = static_cast<unsigned char *> (::operator new (storage_size));
  check ([] { c_void (); });
  check ([] { c_bool (parm{}); });
  check ([] { c_handle (); });
  check ([] { c_initial (parm{}); });
  if (parm_live != 0)
    __builtin_abort ();
}
