// PR c++/128525
// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// A statement-expression (that does not contain an await expression) as the
// operand of co_await.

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
struct DAw {
  int v;
  DAw (int v) : v (v) { trn ("cA", v); }
  DAw (const DAw &o) : v (o.v + 100) { trn ("ccA", v); }
  ~DAw () { trn ("dA", v); }
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { ++await_count; trn ("s", await_count); return await_count == suspend_at; }
  int await_resume () { if (await_count == throw_at) { tr ("throw"); throw 1; } return v; }
};
task f () {
  int a = co_await ({ Obj o (1); DAw{2}; });
  trn ("a", a);
  int b = co_await ({ DAw x (3); Obj o (4); x; });
  b += co_await ({ int i = 5; (void) i; Aw{i}; });
  trn ("b", b);
  co_return;
}

struct expect { task (*fn) (); int susp, thr; const char *trace; };
static const expect expected[] = {
  { f, -1, -1, "c1 cA2 d1 s1 dA2 a2 cA3 c4 ccA103 d4 dA3 s2 dA103 s3 b108 ret " },
  { f, 1, -1, "c1 cA2 d1 s1 DESTROY dA2 " },
  { f, 2, -1, "c1 cA2 d1 s1 dA2 a2 cA3 c4 ccA103 d4 dA3 s2 DESTROY dA103 " },
  { f, 3, -1, "c1 cA2 d1 s1 dA2 a2 cA3 c4 ccA103 d4 dA3 s2 dA103 s3 DESTROY " },
  { f, -1, 1, "c1 cA2 d1 s1 throw dA2 caught " },
  { f, -1, 2, "c1 cA2 d1 s1 dA2 a2 cA3 c4 ccA103 d4 dA3 s2 throw dA103 caught " },
  { f, -1, 3, "c1 cA2 d1 s1 dA2 a2 cA3 c4 ccA103 d4 dA3 s2 dA103 s3 throw caught " },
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
