// { dg-do run }
// { dg-additional-options "-fno-exceptions" }
// When a coroutine is destroyed while it is suspended in the middle of the
// initialization of an aggregate or of an array, the subobjects that have
// been initialized have to be destroyed, also if exceptions are disabled.

#include <coroutine>
#include <initializer_list>

static int live, made;

struct T
{
  int v;
  T (int x) : v (x) { ++live; ++made; }
  T (const T &o) : v (o.v) { ++live; ++made; }
  ~T () { --live; }
};

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () noexcept {}
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

struct aw
{
  int v;
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) {}
  int await_resume () { return v; }
};

struct P { T a; T b; };
struct Q { T a[2]; P p; T c; };

static int use (const P &p) { return p.a.v + p.b.v; }
static int sum (std::initializer_list<T> l)
{
  int s = 0;
  for (const T &t : l)
    s += t.v;
  return s;
}

static int result;

task
agg ()
{
  P p {T (1), T (co_await aw{2})};
  result = p.a.v + p.b.v;
}

task
arr ()
{
  T a[3] = {T (1), T (co_await aw{2}), T (3)};
  result = a[0].v + a[1].v + a[2].v;
}

task
nested ()
{
  Q q {{T (1), T (2)}, {T (3), T (co_await aw{4})}, T (5)};
  result = q.a[0].v + q.a[1].v + q.p.a.v + q.p.b.v + q.c.v;
}

task
nested_arr ()
{
  Q q {{T (1), T (co_await aw{2})}, {T (3), T (4)}, T (5)};
  result = q.a[0].v + q.a[1].v + q.p.a.v + q.p.b.v + q.c.v;
}

task
temp ()
{
  result = use (P {T (1), T (co_await aw{2})});
}

task
ilist ()
{
  result = sum ({T (1), T (2), T (co_await aw{3})});
}

static void
test (task (*fn) (), int at_suspend, int expected)
{
  /* Destroy it while it is suspended in the initializer.  */
  live = made = 0;
  task t = fn ();
  if (made != at_suspend || live != at_suspend || t.h.done ())
    __builtin_abort ();
  t.h.destroy ();
  if (live != 0)
    __builtin_abort ();

  /* And let it run to the end.  */
  live = made = result = 0;
  t = fn ();
  t.h.resume ();
  if (!t.h.done () || result != expected || live != 0)
    __builtin_abort ();
  t.h.destroy ();
}

int
main ()
{
  test (agg, 1, 3);
  test (arr, 1, 6);
  test (nested, 3, 15);
  test (nested_arr, 1, 15);
  test (temp, 1, 3);
  test (ilist, 2, 6);
}
