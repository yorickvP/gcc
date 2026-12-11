// PR c++/105989
// { dg-do run }

// Check that the coroutine frame storage for the variables and promoted
// temporaries of scopes that are not nested in each other is shared.

#include <coroutine>

typedef __SIZE_TYPE__ size_t;

static size_t frame_size;

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return task {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_always initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
    void *operator new (size_t sz)
    {
      frame_size = sz;
      return ::operator new (sz);
    }
  };
  std::coroutine_handle<promise_type> h;
  ~task () { h.destroy (); }
};

struct big
{
  char data[256];
};

/* An awaiter that is as big as BIG.  */

struct awaiter : std::suspend_always
{
  big b;
};

static awaiter
wait ()
{
  return {};
}

static big *ptr;

task
one_scope ()
{
  big b;
  co_await wait ();
  ptr = &b;
}

task
sibling_scopes ()
{
  {
    big b;
    co_await wait ();
    ptr = &b;
  }
  {
    big b;
    co_await wait ();
    ptr = &b;
  }
  {
    big b;
    co_await wait ();
    ptr = &b;
  }
}

task
nested_scopes (int n)
{
  big a;
  ptr = &a;
  for (int i = 0; i < n; i++)
    {
      if (i & 1)
	{
	  big b;
	  co_await wait ();
	  ptr = &b;
	}
      else
	{
	  big c;
	  co_await wait ();
	  ptr = &c;
	}
    }
  {
    big d;
    co_await wait ();
    ptr = &d;
  }
}

struct int_awaiter : std::suspend_always
{
  int v;
  int await_resume () { return v; }
};

/* The body of the loop is in the scope of the condition variable W.  */

task
cond_loop (int n)
{
  while (int w = co_await int_awaiter {{}, n--})
    {
      if (w & 1)
	{
	  big b;
	  co_await wait ();
	  ptr = &b;
	}
      else
	{
	  big c;
	  co_await wait ();
	  ptr = &c;
	}
    }
}

task
one_await ()
{
  co_await wait ();
}

task
sequential_awaits ()
{
  co_await wait ();
  co_await wait ();
  co_await wait ();
  co_await wait ();
  co_await wait ();
}

static size_t
size_of (task t)
{
  return frame_size;
}

int
main ()
{
  size_t one = size_of (one_scope ());
  size_t one_aw = size_of (one_await ());
  /* Each of these needs space for one big object at a time (two for
     NESTED_SCOPES), plus one awaiter.  */
  if (size_of (sibling_scopes ()) >= one + sizeof (big))
    __builtin_abort ();
  if (size_of (nested_scopes (2)) >= one + 2 * sizeof (big))
    __builtin_abort ();
  if (size_of (cond_loop (2)) >= one + sizeof (big))
    __builtin_abort ();
  if (size_of (sequential_awaits ()) >= one_aw + sizeof (big))
    __builtin_abort ();
}
