// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Variables that are not in the coroutine frame because they cannot be live
// at a suspension point: declared in switch and selection statements, with
// cleanups, exceptions, continue and break, and with the coroutine destroyed
// at each suspension point.
#include <coroutine>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <tuple>
#include <new>
static size_t frame_size;
static char trace[8192];
static int trace_len;
static void tr (const char *, ...) __attribute__((format (printf, 1, 2)));
static void
tr (const char *fmt, ...)
{
  va_list ap;
  va_start (ap, fmt);
  trace_len += vsnprintf (trace + trace_len, sizeof trace - trace_len, fmt, ap);
  va_end (ap);
}
static int live;
struct T { int v; T (int v) : v (v) { live++; tr (" T%d", v); } T (const T &o) : v (o.v) { live++; } ~T () { live--; tr (" ~T%d", v); } };
struct task {
  struct promise_type {
    int result = -1;
    task get_return_object () { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_value (int v) { tr (" ret%d", v); result = v; }
    std::suspend_always yield_value (int v) { tr (" y%d", v); return {}; }
    void unhandled_exception () { tr (" unhandled"); result = -2; }
    void *operator new (size_t n) { frame_size = n; return ::operator new (n); }
    void operator delete (void *p) { ::operator delete (p); }
  };
  std::coroutine_handle<promise_type> h;
};
static std::coroutine_handle<> pending;
struct sus { int v; bool await_ready () { return false; } void await_suspend (std::coroutine_handle<> h) { pending = h; tr (" <s%d>", v); } int await_resume () { return v; } };
__attribute__((noinline)) int id (int x) { return x; }

task sw (int n) {
  int acc = 0;
  for (int i = 0; i < n; i++)
    switch (i & 3)
      {
      case 0: acc += co_await sus{1}; break;
      case 1: { T local (5); acc += local.v; break; }
      case 2: co_yield acc; [[fallthrough]];
      default: int z; z = id (3); acc += z; T t (z); acc += t.v;
      }
  co_return acc;
}
struct W { int v; explicit operator bool () const { return v > 0; } };
task ifdecl (int n) {
  int acc = 0;
  if (T x = T (id (n)); x.v > 2) { acc += x.v; }
  if (T y = T (id (n + 1)); y.v > 2) { acc += co_await sus{y.v}; acc += y.v; }
  while (W w = W{id (acc)}) { acc -= w.v / 2 + 1; if (acc < 3) break; }
  T last (acc);
  std::vector<int> v { 1, 2, 3 };
  for (int e : v) acc += e;
  auto [a, b] = std::tuple<int, T> (4, T (40));
  auto l = [&] { return a + b.v + last.v; };
  co_return acc + l ();
}
task eh (int n) {
  int acc = co_await sus{0};
  try
    {
      T a (1);
      std::string s (40, 'x');
      if (n == 1) throw 7;
      acc += (int) s.size ();
    }
  catch (int e) { T c (e); acc += c.v; }
  acc += co_await sus{2};
  T late (9);
  std::string big (100, 'y');
  if (n == 2) throw 5;
  co_return acc + late.v + (int) big.size ();
}
task cont (int n) {
  int acc = 0;
  for (int i = 0; i < n; i++)
    {
      acc += co_await sus{i};
      if (i == 1) continue;
      T t (i * 10);
      if (i == 2) { T u (99); continue; }
      acc += t.v;
      if (i == 4) break;
    }
  co_return acc;
}
static int drive (task t, int destroy_after = -1) {
  int n = 0;
  while (!t.h.done ()) {
    if (n++ == destroy_after) break;
    pending = nullptr; t.h.resume ();
  }
  int r = t.h.done () ? t.h.promise ().result : -99;
  t.h.destroy ();
  tr (" => %d live=%d\n", r, live);
  return r;
}
static const char expected[] =
  " <s1> T5 ~T5 y6 T3 ~T3 T3 ~T3 <s1> T5 ~T5 y24 T3 ~T3 T3 ~T3 <s1> ret37 => 37 live=0\n"
  " T3 ~T3 T4 <s4> ~T4 T2 T40 ~T40 ret54 ~T40 ~T2 => 54 live=0\n"
  " T1 ~T1 T2 ~T2 T0 T40 ~T40 ret50 ~T40 ~T0 => 50 live=0\n"
  " <s0> T1 ~T1 <s2> T9 ret151 ~T9 => 151 live=0\n"
  " <s0> T1 ~T1 T7 ~T7 <s2> T9 ret118 ~T9 => 118 live=0\n"
  " <s0> T1 ~T1 <s2> T9 ~T9 unhandled => -2 live=0\n"
  " <s0> T0 ~T0 <s1> <s2> T20 T99 ~T99 ~T20 <s3> T30 ~T30 <s4> T40 ~T40 ret80 => 80 live=0\n"
  " <s1> => -99 live=0\n"
  " T3 ~T3 T4 <s4> ~T4 => -99 live=0\n"
  " <s0> => -99 live=0\n"
  " <s0> => -99 live=0\n"
  " <s1> T5 ~T5 y6 => -99 live=0\n"
  " T3 ~T3 T4 <s4> ~T4 T2 T40 ~T40 ret54 ~T40 ~T2 => 54 live=0\n"
  " <s0> T1 ~T1 <s2> => -99 live=0\n"
  " <s0> T0 ~T0 <s1> => -99 live=0\n"
  " <s1> T5 ~T5 y6 T3 ~T3 T3 ~T3 <s1> => -99 live=0\n"
  " T3 ~T3 T4 <s4> ~T4 T2 T40 ~T40 ret54 ~T40 ~T2 => 54 live=0\n"
  " <s0> T1 ~T1 <s2> T9 ret151 ~T9 => 151 live=0\n"
  " <s0> T0 ~T0 <s1> <s2> => -99 live=0\n"
  " <s1> T5 ~T5 y6 T3 ~T3 T3 ~T3 <s1> T5 ~T5 y24 => -99 live=0\n"
  " T3 ~T3 T4 <s4> ~T4 T2 T40 ~T40 ret54 ~T40 ~T2 => 54 live=0\n"
  " <s0> T1 ~T1 <s2> T9 ret151 ~T9 => 151 live=0\n"
  " <s0> T0 ~T0 <s1> <s2> T20 T99 ~T99 ~T20 <s3> => -99 live=0\n";

int main ()
{
  drive (sw (9));
  drive (ifdecl (3)); drive (ifdecl (1));
  drive (eh (0)); drive (eh (1)); drive (eh (2));
  drive (cont (6));
  /* Destroy each of them at each of their suspension points.  */
  for (int k = 0; k < 4; k++)
    {
      drive (sw (9), k);
      drive (ifdecl (3), k);
      drive (eh (0), k);
      drive (cont (6), k);
    }
  if (strcmp (trace, expected) != 0)
    {
      fprintf (stderr, "%s\nexpected\n%s", trace, expected);
      abort ();
    }
}
