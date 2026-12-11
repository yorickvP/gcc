// PR c++/125147
// { dg-do run }
// { dg-additional-options "-std=c++26" }
// co_await in the initializer of a structured binding declaration in the
// condition of a while loop.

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
static int vals[] = {1, 2, 3, 0};
struct P { Obj a; int b; explicit operator bool () const { return b != 0; } };
struct PAw {
  int v;
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { ++await_count; trn ("s", await_count); return await_count == suspend_at; }
  P await_resume () { if (await_count == throw_at) { tr ("throw"); throw 1; } return P{Obj (v + 60), v}; }
};

task g2 () {
  int i = 0;
  while (auto [a, b] = co_await PAw{vals[i++]})
    trn ("sb", a.v + b);
  tr ("end");
  co_return;
}

struct expect { task (*fn) (); int susp, thr; const char *trace; };
static const expect expected[] = {
  { g2, -1, -1, "s1 c61 sb62 d61 s2 c62 sb64 d62 s3 c63 sb66 d63 s4 c60 d60 end ret " },
  { g2, 1, -1, "s1 DESTROY " },
  { g2, 2, -1, "s1 c61 sb62 d61 s2 DESTROY " },
  { g2, 3, -1, "s1 c61 sb62 d61 s2 c62 sb64 d62 s3 DESTROY " },
  { g2, 4, -1, "s1 c61 sb62 d61 s2 c62 sb64 d62 s3 c63 sb66 d63 s4 DESTROY " },
  { g2, -1, 1, "s1 throw caught " },
  { g2, -1, 2, "s1 c61 sb62 d61 s2 throw caught " },
  { g2, -1, 3, "s1 c61 sb62 d61 s2 c62 sb64 d62 s3 throw caught " },
  { g2, -1, 4, "s1 c61 sb62 d61 s2 c62 sb64 d62 s3 c63 sb66 d63 s4 throw caught " },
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
