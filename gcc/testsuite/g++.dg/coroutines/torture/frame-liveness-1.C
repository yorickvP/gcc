// { dg-do run }
// Variables that cannot be live while the coroutine is suspended do not need
// space in the coroutine frame: those of a scope that contains no suspension
// point, and those that are declared after the last suspension point of
// their block.
#include <coroutine>
#include <cstddef>
#include <cstring>

static std::size_t frame_size;
static int live;
static long acc;

struct T {
  int v;
  T (int v) : v (v) { live++; }
  T (const T &o) : v (o.v) { live++; }
  ~T () { live--; }
};

struct task {
  struct promise_type {
    task get_return_object ()
    { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { __builtin_abort (); }
    void *operator new (std::size_t n)
    { frame_size = n; return ::operator new (n); }
    void operator delete (void *p) { ::operator delete (p); }
  };
  std::coroutine_handle<promise_type> h;
};

static std::coroutine_handle<> pending;
struct sus {
  int v;
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<> h) { pending = h; }
  int await_resume () { return v; }
};

__attribute__((noinline)) static int
sum (const char *p, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += p[i];
  return s;
}

#define BIG 4096

/* The buffer is in a scope with no suspension point.  */
task
scope_local (int n)
{
  for (int i = 0; i < n; i++)
    {
      {
	char buf[BIG];
	memset (buf, i + 1, sizeof buf);
	acc += sum (buf, sizeof buf);
      }
      acc += co_await sus{i};
    }
}

/* The buffer is declared after the last suspension point of its block
   (which is executed more than once).  */
task
decl_after (int n)
{
  for (int i = 0; i < n; i++)
    {
      acc += co_await sus{i};
      char buf[BIG];
      memset (buf, i + 1, sizeof buf);
      acc += sum (buf, sizeof buf);
      T t (i);
      acc += t.v;
    }
  char buf2[BIG];
  memset (buf2, 1, sizeof buf2);
  acc += sum (buf2, sizeof buf2);
}

/* Here it is live across the suspension, and has to be preserved.  */
task
live_across (int n)
{
  for (int i = 0; i < n; i++)
    {
      char buf[BIG];
      memset (buf, i + 1, sizeof buf);
      acc += co_await sus{i};
      acc += sum (buf, sizeof buf);
    }
}

/* Likewise, when the suspension point is in a nested statement.  */
task
live_nested (int n)
{
  char buf[BIG];
  memset (buf, 3, sizeof buf);
  T t (5);
  for (int i = 0; i < n; i++)
    if (i & 1)
      {
	acc += co_await sus{i};
      }
  acc += sum (buf, sizeof buf) + t.v;
}

/* Likewise when it is in the initializer of the variable itself, or of a
   later one.  */
struct P { int a; char buf[BIG]; int b; };
task
live_init ()
{
  P p = { co_await sus{1}, { 1, 2, 3 }, co_await sus{2} };
  acc += p.a + p.b + sum (p.buf, sizeof p.buf);
  T t (4);
  int k = co_await sus{3};
  acc += t.v + k;
}

/* Control is transferred back past the declaration, to a suspension point
   that precedes it.  */
task
jump_back ()
{
  int n = 0;
 again:
  acc += co_await sus{n};
  char buf[BIG];
  memset (buf, n + 1, sizeof buf);
  T t (n);
  acc += sum (buf, sizeof buf) + t.v;
  if (++n < 3)
    goto again;
}

/* Scopes with no suspension point, with cleanups, exceptions and jumps.  */
task
mixed (int n)
{
  T outer (1);
  for (int i = 0; i < n; i++)
    {
      {
	T a (i);
	char pad[64];
	memset (pad, i, sizeof pad);
	auto l = [&] { return a.v + pad[5]; };
	try
	  {
	    T b (2);
	    if (i == 1)
	      throw 42;
	    acc += l ();
	  }
	catch (int e)
	  {
	    T c (e);
	    acc += c.v;
	  }
	if (i == 2)
	  continue;
	{
	  T d (7);
	  acc += d.v;
	  if (i == 3)
	    break;
	}
      }
      acc += co_await sus{i} + outer.v;
      int k = i * 2;
      T e (k);
      acc += e.v;
    }
  if (live != 1)
    __builtin_abort ();
}

static long
run (task t)
{
  acc = 0;
  while (!t.h.done ())
    {
      auto h = pending;
      pending = nullptr;
      h.resume ();
    }
  t.h.destroy ();
  if (live != 0)
    __builtin_abort ();
  return acc;
}

int
main ()
{
  if (run (scope_local (3)) != 20483 || frame_size >= BIG)
    __builtin_abort ();
  if (run (decl_after (3)) != 28678 || frame_size >= BIG)
    __builtin_abort ();
  if (run (live_across (3)) != 24579 || frame_size < BIG)
    __builtin_abort ();
  if (run (live_nested (4)) != 12297 || frame_size < BIG)
    __builtin_abort ();
  if (run (live_init ()) != 16 || frame_size < BIG)
    __builtin_abort ();
  if (run (jump_back ()) != 24582 || frame_size >= BIG)
    __builtin_abort ();
  if (run (mixed (5)) != 71)
    __builtin_abort ();
  /* Destroyed while it is suspended.  */
  task t = mixed (5);
  if (live != 1)
    __builtin_abort ();
  t.h.destroy ();
  if (live != 0)
    __builtin_abort ();
}
