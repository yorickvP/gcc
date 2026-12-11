// PR c++/125147
// { dg-do run }
// { dg-additional-options "-std=c++20" }
// co_await in the declaration in the condition of a for or while loop: the
// variable is constructed and destroyed on each iteration, is alive in the
// body and in the increment, and is destroyed on break, continue, exceptions
// and when the coroutine is destroyed while it is suspended.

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

task f1 () {
  int i = 0;
  for (Obj s (50); Obj v = co_await ObjAw{vals[i]}; tr ("inc"), ++i)
    trn ("body", v.v);
  tr ("end");
  co_return;
}

task f2 () {
  int i = 0;
  for (; Obj v = co_await ObjAw{vals[i]}; ++i)
    {
      if (v.v == 2) { tr ("cont"); continue; }
      if (v.v == 3) { tr ("brk"); break; }
      trn ("body", v.v);
      Obj w (co_await Aw{v.v + 10});
    }
  tr ("end");
  co_return;
}

task f3 () {
  int i = 0;
  while (Obj v = co_await ObjAw{vals[i++]})
    {
      trn ("body", v.v);
      Obj w (co_await Aw{v.v + 10});
      if (v.v == 2) { tr ("cont"); continue; }
    }
  tr ("end");
  co_return;
}

// Await in the increment too.
task f4 () {
  int i = 0;
  for (; Obj v = co_await ObjAw{vals[i]}; i += co_await Aw{1})
    {
      if (v.v == 2) { tr ("cont"); continue; }
      trn ("body", v.v);
    }
  tr ("end");
  co_return;
}

// Scalar condition variable, temporaries in the initializer.
task f5 () {
  int i = 0;
  for (; int v = (Obj (co_await Aw{vals[i]} + 20)).v - 20; ++i)
    trn ("body", v);
  tr ("end");
  co_return;
}

// Unbraced body with an await in an if condition; nested cond-decl loops.
task g1 () {
  int i = 0;
  for (; Obj v = co_await ObjAw{vals[i]}; ++i)
    if (co_await Aw{v.v} == 2)
      tr ("two");
  int j = 0;
  while (Obj v = co_await ObjAw{vals[j++]})
    for (int k = 0; Obj w = co_await ObjAw{k < v.v - 1 ? 7 : 0}; ++k)
      trn ("in", w.v + v.v);
  tr ("end");
  co_return;
}

struct expect { task (*fn) (); int susp, thr; const char *trace; };
static const expect expected[] = {
  { f1, -1, -1, "c50 s1 c1 body1 inc d1 s2 c2 body2 inc d2 s3 c3 body3 inc d3 s4 c0 d0 d50 end ret " },
  { f1, 1, -1, "c50 s1 DESTROY d50 " },
  { f1, 2, -1, "c50 s1 c1 body1 inc d1 s2 DESTROY d50 " },
  { f1, 3, -1, "c50 s1 c1 body1 inc d1 s2 c2 body2 inc d2 s3 DESTROY d50 " },
  { f1, 4, -1, "c50 s1 c1 body1 inc d1 s2 c2 body2 inc d2 s3 c3 body3 inc d3 s4 DESTROY d50 " },
  { f1, 5, -1, "c50 s1 c1 body1 inc d1 s2 c2 body2 inc d2 s3 c3 body3 inc d3 s4 c0 d0 d50 end ret " },
  { f1, -1, 1, "c50 s1 throw d50 caught " },
  { f1, -1, 2, "c50 s1 c1 body1 inc d1 s2 throw d50 caught " },
  { f1, -1, 3, "c50 s1 c1 body1 inc d1 s2 c2 body2 inc d2 s3 throw d50 caught " },
  { f1, -1, 4, "c50 s1 c1 body1 inc d1 s2 c2 body2 inc d2 s3 c3 body3 inc d3 s4 throw d50 caught " },
  { f1, -1, 5, "c50 s1 c1 body1 inc d1 s2 c2 body2 inc d2 s3 c3 body3 inc d3 s4 c0 d0 d50 end ret " },
  { f2, -1, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 cont d2 s4 c3 brk d3 end ret " },
  { f2, 1, -1, "s1 DESTROY " },
  { f2, 2, -1, "s1 c1 body1 s2 DESTROY d1 " },
  { f2, 3, -1, "s1 c1 body1 s2 c11 d11 d1 s3 DESTROY " },
  { f2, 4, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 cont d2 s4 DESTROY " },
  { f2, 5, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 cont d2 s4 c3 brk d3 end ret " },
  { f2, 6, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 cont d2 s4 c3 brk d3 end ret " },
  { f2, -1, 1, "s1 throw caught " },
  { f2, -1, 2, "s1 c1 body1 s2 throw d1 caught " },
  { f2, -1, 3, "s1 c1 body1 s2 c11 d11 d1 s3 throw caught " },
  { f2, -1, 4, "s1 c1 body1 s2 c11 d11 d1 s3 c2 cont d2 s4 throw caught " },
  { f2, -1, 5, "s1 c1 body1 s2 c11 d11 d1 s3 c2 cont d2 s4 c3 brk d3 end ret " },
  { f2, -1, 6, "s1 c1 body1 s2 c11 d11 d1 s3 c2 cont d2 s4 c3 brk d3 end ret " },
  { f3, -1, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 c3 body3 s6 c13 d13 d3 s7 c0 d0 end ret " },
  { f3, 1, -1, "s1 DESTROY " },
  { f3, 2, -1, "s1 c1 body1 s2 DESTROY d1 " },
  { f3, 3, -1, "s1 c1 body1 s2 c11 d11 d1 s3 DESTROY " },
  { f3, 4, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 DESTROY d2 " },
  { f3, 5, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 DESTROY " },
  { f3, 6, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 c3 body3 s6 DESTROY d3 " },
  { f3, 7, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 c3 body3 s6 c13 d13 d3 s7 DESTROY " },
  { f3, 8, -1, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 c3 body3 s6 c13 d13 d3 s7 c0 d0 end ret " },
  { f3, -1, 1, "s1 throw caught " },
  { f3, -1, 2, "s1 c1 body1 s2 throw d1 caught " },
  { f3, -1, 3, "s1 c1 body1 s2 c11 d11 d1 s3 throw caught " },
  { f3, -1, 4, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 throw d2 caught " },
  { f3, -1, 5, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 throw caught " },
  { f3, -1, 6, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 c3 body3 s6 throw d3 caught " },
  { f3, -1, 7, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 c3 body3 s6 c13 d13 d3 s7 throw caught " },
  { f3, -1, 8, "s1 c1 body1 s2 c11 d11 d1 s3 c2 body2 s4 c12 cont d12 d2 s5 c3 body3 s6 c13 d13 d3 s7 c0 d0 end ret " },
  { f4, -1, -1, "s1 c1 body1 s2 d1 s3 c2 cont s4 d2 s5 c3 body3 s6 d3 s7 c0 d0 end ret " },
  { f4, 1, -1, "s1 DESTROY " },
  { f4, 2, -1, "s1 c1 body1 s2 DESTROY d1 " },
  { f4, 3, -1, "s1 c1 body1 s2 d1 s3 DESTROY " },
  { f4, 4, -1, "s1 c1 body1 s2 d1 s3 c2 cont s4 DESTROY d2 " },
  { f4, 5, -1, "s1 c1 body1 s2 d1 s3 c2 cont s4 d2 s5 DESTROY " },
  { f4, 6, -1, "s1 c1 body1 s2 d1 s3 c2 cont s4 d2 s5 c3 body3 s6 DESTROY d3 " },
  { f4, 7, -1, "s1 c1 body1 s2 d1 s3 c2 cont s4 d2 s5 c3 body3 s6 d3 s7 DESTROY " },
  { f4, -1, 1, "s1 throw caught " },
  { f4, -1, 2, "s1 c1 body1 s2 throw d1 caught " },
  { f4, -1, 3, "s1 c1 body1 s2 d1 s3 throw caught " },
  { f4, -1, 4, "s1 c1 body1 s2 d1 s3 c2 cont s4 throw d2 caught " },
  { f4, -1, 5, "s1 c1 body1 s2 d1 s3 c2 cont s4 d2 s5 throw caught " },
  { f4, -1, 6, "s1 c1 body1 s2 d1 s3 c2 cont s4 d2 s5 c3 body3 s6 throw d3 caught " },
  { f4, -1, 7, "s1 c1 body1 s2 d1 s3 c2 cont s4 d2 s5 c3 body3 s6 d3 s7 throw caught " },
  { f5, -1, -1, "s1 c21 d21 body1 s2 c22 d22 body2 s3 c23 d23 body3 s4 c20 d20 end ret " },
  { f5, 1, -1, "s1 DESTROY " },
  { f5, 2, -1, "s1 c21 d21 body1 s2 DESTROY " },
  { f5, 3, -1, "s1 c21 d21 body1 s2 c22 d22 body2 s3 DESTROY " },
  { f5, 4, -1, "s1 c21 d21 body1 s2 c22 d22 body2 s3 c23 d23 body3 s4 DESTROY " },
  { f5, -1, 1, "s1 throw caught " },
  { f5, -1, 2, "s1 c21 d21 body1 s2 throw caught " },
  { f5, -1, 3, "s1 c21 d21 body1 s2 c22 d22 body2 s3 throw caught " },
  { f5, -1, 4, "s1 c21 d21 body1 s2 c22 d22 body2 s3 c23 d23 body3 s4 throw caught " },
  { g1, -1, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 c7 in9 d7 s12 c0 d0 d2 s13 c3 s14 c7 in10 d7 s15 c7 in10 d7 s16 c0 d0 d3 s17 c0 d0 end ret " },
  { g1, 1, -1, "s1 DESTROY " },
  { g1, 2, -1, "s1 c1 s2 DESTROY d1 " },
  { g1, 3, -1, "s1 c1 s2 d1 s3 DESTROY " },
  { g1, 4, -1, "s1 c1 s2 d1 s3 c2 s4 DESTROY d2 " },
  { g1, 5, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 DESTROY " },
  { g1, 6, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 DESTROY d3 " },
  { g1, 7, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 DESTROY " },
  { g1, 8, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 DESTROY " },
  { g1, 9, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 DESTROY d1 " },
  { g1, 10, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 DESTROY " },
  { g1, 11, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 DESTROY d2 " },
  { g1, 12, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 c7 in9 d7 s12 DESTROY d2 " },
  { g1, 13, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 c7 in9 d7 s12 c0 d0 d2 s13 DESTROY " },
  { g1, 14, -1, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 c7 in9 d7 s12 c0 d0 d2 s13 c3 s14 DESTROY d3 " },
  { g1, -1, 1, "s1 throw caught " },
  { g1, -1, 2, "s1 c1 s2 throw d1 caught " },
  { g1, -1, 3, "s1 c1 s2 d1 s3 throw caught " },
  { g1, -1, 4, "s1 c1 s2 d1 s3 c2 s4 throw d2 caught " },
  { g1, -1, 5, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 throw caught " },
  { g1, -1, 6, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 throw d3 caught " },
  { g1, -1, 7, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 throw caught " },
  { g1, -1, 8, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 throw caught " },
  { g1, -1, 9, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 throw d1 caught " },
  { g1, -1, 10, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 throw caught " },
  { g1, -1, 11, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 throw d2 caught " },
  { g1, -1, 12, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 c7 in9 d7 s12 throw d2 caught " },
  { g1, -1, 13, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 c7 in9 d7 s12 c0 d0 d2 s13 throw caught " },
  { g1, -1, 14, "s1 c1 s2 d1 s3 c2 s4 two d2 s5 c3 s6 d3 s7 c0 d0 s8 c1 s9 c0 d0 d1 s10 c2 s11 c7 in9 d7 s12 c0 d0 d2 s13 c3 s14 throw d3 caught " },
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
