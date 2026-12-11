// PR c++/124719
// { dg-do run }
// { dg-additional-options "-std=c++23" }
// The awaiter returned by yield_value for a co_yield in a for-range-initializer
// lives until the end of the loop (P2718R0).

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

struct R { const int *b, *e; const int *begin () const { return b; } const int *end () const { return e; } };
struct RAw {
  Obj o; int data[2];
  RAw (int v) : o (v), data {v, v + 1} {}
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { ++await_count; trn ("s", await_count); return await_count == suspend_at; }
  R await_resume () { if (await_count == throw_at) { tr ("throw"); throw 1; } return R{data, data + 2}; }
};
struct gen {
  struct promise_type {
    gen get_return_object () { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    RAw yield_value (const Obj &o) { return RAw (o.v * 10); }
    void return_void () { tr ("ret"); }
    void unhandled_exception () { tr ("caught"); }
  };
  std::coroutine_handle<promise_type> h;
};
gen f () {
  for (int x : co_yield Obj (3))
    { co_await Aw{x}; trn ("x", x); }
  co_return;
}
static const char *const expected[] = {
  "c3 c30 s1 s2 x30 s3 x31 d30 d3 ret ",
  "c3 c30 s1 d30 d3 ",
  "c3 c30 s1 s2 d30 d3 ",
  "c3 c30 s1 s2 x30 s3 d30 d3 ",
};

int main ()
{
  for (int s = 0; s <= 3; ++s)
    {
      trace_buf[0] = 0; await_count = 0; suspend_at = s ? s : -1; live = 0;
      gen g = f ();
      g.h.destroy ();
      if (live)
	trn ("LIVE", live);
      if (strcmp (trace_buf, expected[s]))
	{
	  printf ("%d: got %s\n   expected %s\n", s, trace_buf, expected[s]);
	  abort ();
	}
    }
}
