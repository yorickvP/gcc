// PR c++/124719
// { dg-do run }
// { dg-additional-options "-std=c++23" }
// In C++23 the lifetime of every temporary in a for-range-initializer is
// extended to the end of the loop (P2718R0); that includes the awaiter of a
// co_await ([expr.await]/3.4), and temporaries in an arm of a conditional.
// Each is destroyed exactly once, also when an exception is thrown and when
// the coroutine is destroyed while it is suspended.

// Shared harness: objects that log construction/destruction, an awaiter that
// can suspend / throw at a chosen await, and a task that main can destroy.
#include <coroutine>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <exception>

static char trace_buf[8192];
static void tr (const char *s) { strcat (trace_buf, s); strcat (trace_buf, " "); }
static void trn (const char *s, int n) { char b[32]; snprintf (b, sizeof b, "%s%d", s, n); tr (b); }

static int live;
struct Obj {
  int v;
  Obj (int v) : v (v) { ++live; trn ("c", v); }
  Obj (const Obj &o) : v (o.v + 100) { ++live; trn ("cc", v); }
  ~Obj () { --live; trn ("d", v); }
  explicit operator bool () const { return v != 0; }
};

// Await number N (counted from 1) suspends if N == suspend_at, throws from
// await_resume if N == throw_at.
static int await_count, suspend_at = -1, throw_at = -1;
struct Aw {
  int v;
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) {
    ++await_count; trn ("s", await_count);
    return await_count == suspend_at;
  }
  int await_resume () {
    if (await_count == throw_at) { tr ("throw"); throw 1; }
    return v;
  }
};
struct ObjAw {
  int v;
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) {
    ++await_count; trn ("s", await_count);
    return await_count == suspend_at;
  }
  Obj await_resume () {
    if (await_count == throw_at) { tr ("throw"); throw 1; }
    return Obj (v);
  }
};

struct task {
  struct promise_type {
    task get_return_object () { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () { tr ("ret"); }
    void unhandled_exception () { tr ("caught"); }
  };
  std::coroutine_handle<promise_type> h;
};

// Run COROFN with the given suspend/throw settings; if it suspends, destroy it.
template <typename F>
static const char *run (F f, int susp, int thr)
{
  trace_buf[0] = 0; await_count = 0; suspend_at = susp; throw_at = thr; live = 0;
  task t = f ();
  if (!t.h.done ()) tr ("DESTROY");
  t.h.destroy ();
  if (live) trn ("LIVE", live);
  return trace_buf;
}
struct R {
  const int *b, *e;
  const int *begin () const { return b; }
  const int *end () const { return e; }
};
// An awaiter that owns the range.
struct RAw {
  Obj o;
  int data[3];
  RAw (int v) : o (v), data {v, v + 1, v + 2} {}
  RAw (const RAw &) = delete;
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) {
    ++await_count; trn ("s", await_count);
    return await_count == suspend_at;
  }
  R await_resume () {
    if (await_count == throw_at) { tr ("throw"); throw 1; }
    return R{data, data + 3};
  }
};
// The same, but trivially destructible (its storage must stay valid).
struct TAw {
  int data[3];
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) {
    ++await_count; trn ("s", await_count);
    return await_count == suspend_at;
  }
  R await_resume () {
    if (await_count == throw_at) { tr ("throw"); throw 1; }
    return R{data, data + 3};
  }
};
template <typename T> T &&fwd (T &&t) { return static_cast<T &&> (t); }
RAw make (const Obj &o) { return RAw (o.v * 10); }
static bool gc;
static R gr = { nullptr, nullptr };

task f1 () {
  for (int x : co_await fwd (RAw (1)))
    {
      trn ("x", x);
      co_await Aw{x};
    }
  tr ("A");
  for (int x : co_await RAw (2))
    {
      trn ("x", x);
      if (x == 3) break;
      co_await Aw{x};
    }
  tr ("B");
  for (int x : co_await make (Obj (3)))
    trn ("x", x);
  tr ("C");
  co_return;
}

task f2 () {
  for (int x : co_await TAw{{1, 2, 3}})
    {
      // Something with frame variables of its own, in another scope.
      { int y[8] = {9, 9, 9, 9, 9, 9, 9, 9}; co_await Aw{y[x]}; }
      trn ("x", x);
    }
  for (int i = 0; i < 2; ++i)
    {
      gc = i;
      for (int x : gc ? co_await RAw (4) : gr)
	trn ("x", x);
      tr ("D");
    }
  co_return;
}

// An extended temporary in an arm of a conditional expression; the flag
// that records whether it has to be destroyed must survive suspensions.
struct H {
  Obj o;
  int data[3];
  H (int v) : o (v), data {v, v + 1, v + 2} {}
  R get () const { return R{data, data + 3}; }
};
task f3 () {
  for (int i = 0; i < 2; ++i)
    {
      gc = !i;
      for (int x : gc ? H (5).get () : gr)
	{
	  co_await Aw{x};
	  trn ("x", x);
	}
    }
  co_return;
}

struct expect { task (*fn) (); int susp, thr; const char *trace; };
static const expect expected[] = {
  { f1, -1, -1, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 x30 x31 x32 d30 d3 C ret " },
  { f1, 1, -1, "c1 s1 DESTROY d1 " },
  { f1, 2, -1, "c1 s1 x1 s2 DESTROY d1 " },
  { f1, 3, -1, "c1 s1 x1 s2 x2 s3 DESTROY d1 " },
  { f1, 4, -1, "c1 s1 x1 s2 x2 s3 x3 s4 DESTROY d1 " },
  { f1, 5, -1, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 DESTROY d2 " },
  { f1, 6, -1, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 DESTROY d2 " },
  { f1, 7, -1, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 DESTROY d30 d3 " },
  { f1, 8, -1, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 x30 x31 x32 d30 d3 C ret " },
  { f1, 9, -1, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 x30 x31 x32 d30 d3 C ret " },
  { f1, 10, -1, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 x30 x31 x32 d30 d3 C ret " },
  { f1, -1, 1, "c1 s1 throw d1 caught " },
  { f1, -1, 2, "c1 s1 x1 s2 throw d1 caught " },
  { f1, -1, 3, "c1 s1 x1 s2 x2 s3 throw d1 caught " },
  { f1, -1, 4, "c1 s1 x1 s2 x2 s3 x3 s4 throw d1 caught " },
  { f1, -1, 5, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 throw d2 caught " },
  { f1, -1, 6, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 throw d2 caught " },
  { f1, -1, 7, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 throw d30 d3 caught " },
  { f1, -1, 8, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 x30 x31 x32 d30 d3 C ret " },
  { f1, -1, 9, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 x30 x31 x32 d30 d3 C ret " },
  { f1, -1, 10, "c1 s1 x1 s2 x2 s3 x3 s4 d1 A c2 s5 x2 s6 x3 d2 B c3 c30 s7 x30 x31 x32 d30 d3 C ret " },
  { f2, -1, -1, "s1 s2 x1 s3 x2 s4 x3 D c4 s5 x4 x5 x6 d4 D ret " },
  { f2, 1, -1, "s1 DESTROY " },
  { f2, 2, -1, "s1 s2 DESTROY " },
  { f2, 3, -1, "s1 s2 x1 s3 DESTROY " },
  { f2, 4, -1, "s1 s2 x1 s3 x2 s4 DESTROY " },
  { f2, 5, -1, "s1 s2 x1 s3 x2 s4 x3 D c4 s5 DESTROY d4 " },
  { f2, 6, -1, "s1 s2 x1 s3 x2 s4 x3 D c4 s5 x4 x5 x6 d4 D ret " },
  { f2, 7, -1, "s1 s2 x1 s3 x2 s4 x3 D c4 s5 x4 x5 x6 d4 D ret " },
  { f2, -1, 1, "s1 throw caught " },
  { f2, -1, 2, "s1 s2 throw caught " },
  { f2, -1, 3, "s1 s2 x1 s3 throw caught " },
  { f2, -1, 4, "s1 s2 x1 s3 x2 s4 throw caught " },
  { f2, -1, 5, "s1 s2 x1 s3 x2 s4 x3 D c4 s5 throw d4 caught " },
  { f2, -1, 6, "s1 s2 x1 s3 x2 s4 x3 D c4 s5 x4 x5 x6 d4 D ret " },
  { f2, -1, 7, "s1 s2 x1 s3 x2 s4 x3 D c4 s5 x4 x5 x6 d4 D ret " },
  { f3, -1, -1, "c5 s1 x5 s2 x6 s3 x7 d5 ret " },
  { f3, 1, -1, "c5 s1 DESTROY d5 " },
  { f3, 2, -1, "c5 s1 x5 s2 DESTROY d5 " },
  { f3, 3, -1, "c5 s1 x5 s2 x6 s3 DESTROY d5 " },
  { f3, -1, 1, "c5 s1 throw d5 caught " },
  { f3, -1, 2, "c5 s1 x5 s2 throw d5 caught " },
  { f3, -1, 3, "c5 s1 x5 s2 x6 s3 throw d5 caught " },
};

int main ()
{
  int fails = 0;
  for (const expect &e : expected)
    {
      const char *got = run (e.fn, e.susp, e.thr);
      if (strcmp (got, e.trace))
	{
	  printf ("susp %d throw %d:\n  got:      %s\n  expected: %s\n",
		  e.susp, e.thr, got, e.trace);
	  ++fails;
	}
    }
  if (fails)
    abort ();
}
