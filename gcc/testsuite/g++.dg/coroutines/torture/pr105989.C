// PR c++/105989
// { dg-do run }

// The coroutine frame storage of variables (and promoted temporaries) of
// scopes that are not nested in each other is shared.  Check that objects
// in such scopes do not disturb each other, that they are constructed and
// destroyed properly, and that destroying the coroutine while it is
// suspended in any of the scopes destroys exactly the live objects.

#include <coroutine>

static int live;
static int live_ids[64];

struct obj
{
  obj *self;
  int id;
  int vals[16];

  explicit obj (int i) : self (this), id (i)
  {
    for (int k = 0; k < 16; k++)
      vals[k] = i * 100 + k;
    if (live_ids[id]++)
      __builtin_abort ();
    ++live;
  }
  obj (const obj &o) = delete;
  ~obj ()
  {
    check ();
    if (live_ids[id]-- != 1)
      __builtin_abort ();
    self = nullptr;
    for (int k = 0; k < 16; k++)
      vals[k] = -1;
    --live;
  }
  void check () const
  {
    if (self != this)
      __builtin_abort ();
    for (int k = 0; k < 16; k++)
      if (vals[k] != id * 100 + k)
	__builtin_abort ();
  }
};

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
    void unhandled_exception () { __builtin_abort (); }
  };
  std::coroutine_handle<promise_type> h;
};

/* An awaiter with state that is checked at each step.  */

struct awaiter : obj
{
  int value;
  awaiter (int i, int v) : obj (i), value (v) {}
  bool await_ready () { check (); return false; }
  void await_suspend (std::coroutine_handle<>) { check (); }
  int await_resume () { check (); return value; }
};

static awaiter
wait (int id, int v)
{
  return awaiter (id, v);
}

struct pair
{
  obj first;
  int second;
  pair (int id, int v) : first (id), second (v) {}
};

static pair
make_pair (int id, int v)
{
  return pair (id, v);
}

struct cond_obj : obj
{
  int n;
  cond_obj (int id, int v) : obj (id), n (v) {}
  explicit operator bool () const { check (); return n > 0; }
};

static int sum;

task
coro (int n)
{
  {
    obj a (1);
    int x = co_await wait (40, 10);
    a.check ();
    sum += x;
  }
  {
    obj b (2);
    sum += co_await wait (41, 20);
    b.check ();
    {
      obj c (3);
      sum += co_await wait (42, 30);
      b.check ();
      c.check ();
    }
    {
      obj d (4);
      int y = co_await wait (43, 40);
      b.check ();
      d.check ();
      sum += y;
    }
    b.check ();
  }
  for (int i = 0; i < n; i++)
    {
      obj e (5);
      sum += co_await wait (44, 50 + i);
      e.check ();
      if (i & 1)
	{
	  obj f (6);
	  sum += co_await wait (45, 60);
	  e.check ();
	  f.check ();
	}
      else
	{
	  obj g (7);
	  sum += co_await wait (46, 70);
	  e.check ();
	  g.check ();
	}
    }
  switch (co_await wait (47, n))
    {
    case 3:
      {
	obj h (8);
	sum += co_await wait (48, 80);
	h.check ();
      }
      [[fallthrough]];
    case 4:
      {
	obj i (9);
	sum += co_await wait (49, 90);
	i.check ();
      }
      break;
    default:
      __builtin_abort ();
    }
  /* Several awaits in one statement.  */
  sum += co_await wait (50, co_await wait (51, 1) + co_await wait (52, 2));
  /* Lifetime-extended temporaries live until the end of the scope, which
     contains further statements with awaits.  */
  {
    const pair &p = make_pair (10, co_await wait (53, 100));
    sum += co_await wait (54, p.second);
    p.first.check ();
    {
      obj j (11);
      sum += co_await wait (55, 110);
      p.first.check ();
      j.check ();
    }
    auto &&[o, v] = make_pair (12, co_await wait (56, 120));
    sum += co_await wait (57, v);
    p.first.check ();
    o.check ();
  }
  /* The scope of a variable declared in a loop condition contains the loop
     body.  */
  {
    int left = 2;
    while (cond_obj c = cond_obj (16, co_await wait (60, left--)))
      {
	obj p (17);
	sum += co_await wait (61, c.n);
	c.check ();
	p.check ();
      }
    for (int i = 2; cond_obj c = cond_obj (18, i); i--)
      {
	obj p (19);
	sum += co_await wait (63, c.n);
	c.check ();
	p.check ();
      }
  }
  /* Exceptions thrown from a scope with live objects.  */
  try
    {
      obj k (13);
      sum += co_await wait (58, 130);
      throw 1;
    }
  catch (int)
    {
      obj l (14);
      l.check ();
    }
  {
    obj m (15);
    sum += co_await wait (59, 140);
    m.check ();
  }
}

static const int expected
  = (10 + 20 + 30 + 40 + (50 + 70 + 51 + 60 + 52 + 70) + 80 + 90 + 3
     + 100 + 110 + 120 + (2 + 1) + (2 + 1) + 130 + 140);

int
main ()
{
  /* Run to completion.  */
  task t = coro (3);
  int steps = 0;
  while (!t.h.done ())
    {
      t.h.resume ();
      ++steps;
    }
  if (sum != expected || live != 0)
    __builtin_abort ();
  t.h.destroy ();
  if (live != 0)
    __builtin_abort ();

  /* Destroy the coroutine at each of its suspension points.  */
  for (int k = 0; k < steps; k++)
    {
      sum = 0;
      task u = coro (3);
      for (int r = 0; r < k; r++)
	u.h.resume ();
      if (u.h.done ())
	__builtin_abort ();
      u.h.destroy ();
      if (live != 0)
	__builtin_abort ();
      for (int id = 0; id < 64; id++)
	if (live_ids[id])
	  __builtin_abort ();
    }
}
