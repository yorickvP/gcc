// PR c++/124719
// { dg-do run }
// { dg-additional-options "-std=c++23 -fno-exceptions" }
// Without exceptions, a temporary whose lifetime is extended to that of a
// variable (including the awaiter of a co_await in a for-range-initializer)
// is still destroyed when the coroutine is destroyed while it is suspended
// at an await expression in the rest of the initializer.

#include <coroutine>
#include <cstdlib>

static int live, cnt, suspend_at;

struct Range {
  int b, e;
  Range (int b, int e) : b (b), e (e) { ++live; }
  ~Range () { --live; }
  static int arr[10];
  const int *begin () const { return arr + b; }
  const int *end () const { return arr + e; }
};
int Range::arr[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

// An awaiter that owns the range that it returns.
struct SelfAw {
  Range r;
  SelfAw (int b, int e) : r (b, e) { ++live; }
  ~SelfAw () { --live; }
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { return ++cnt == suspend_at; }
  Range &await_resume () { return r; }
};

struct Aw {
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { return ++cnt == suspend_at; }
  int await_resume () { return 1; }
};

struct Obj {
  int arr[2] = { 1, 2 };
  Obj () { ++live; }
  ~Obj () { --live; }
  const int *begin () const { return arr; }
  const int *end () const { return arr + 2; }
};
static const Obj &id (const Obj &o, int) { return o; }

struct A { const Obj &r; int k; };

struct task {
  struct promise_type {
    task get_return_object ()
    { return { std::coroutine_handle<promise_type>::from_promise (*this) }; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
  std::coroutine_handle<promise_type> h;
};

static int gx, sum;

task t1 ()
{
  for (int x : co_await SelfAw{1, 3})
    sum += x;
  co_return;
}

task t2 ()
{
  for (int x : gx ? co_await SelfAw{1, 3} : co_await SelfAw{3, 5})
    sum += x;
  co_return;
}

task t3 ()
{
  for (int x : id (Obj (), co_await Aw{}))
    sum += x;
  co_return;
}

task t4 ()
{
  A a = { Obj (), co_await Aw{} };
  sum += a.k;
  co_return;
}

template <typename F>
static void check (F f, int n)
{
  // Run to completion, then destroy at each of the N suspension points.
  for (int s = 0; s <= n; ++s)
    {
      cnt = 0;
      suspend_at = s ? s : -1;
      live = 0;
      task t = f ();
      if (s && t.h.done ())
	abort ();
      t.h.destroy ();
      if (live)
	abort ();
    }
}

int main ()
{
  check (t1, 1);
  for (gx = 0; gx < 2; ++gx)
    check (t2, 1);
  check (t3, 1);
  check (t4, 1);
}
