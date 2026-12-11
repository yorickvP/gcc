// PR c++/102508
// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// co_return in a statement-expression (with or without await expressions in
// the statement-expression or in the rest of the full expression), and
// statement-expressions with await expressions in co_yield and co_return
// operands, in a range-for initializer and in a lambda.
#include "stmt-expr.h"
struct gen {
  struct promise_type {
    int val;
    gen get_return_object () { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    std::suspend_never yield_value (int v) { trn ("y", v); return {}; }
    void return_value (int v) { trn ("rv", v); }
    void unhandled_exception () { tr ("caught"); }
  };
  std::coroutine_handle<promise_type> h;
};
static bool gc;
gen g1 () {
  co_yield ({ Obj a (1); co_await Aw{2}; });
  int r = co_await Aw{3} + ({ Obj b (4); if (gc) co_return 5; 6; });
  trn ("r", r);
  int s = ({ Obj c (7); if (!gc) co_return co_await Aw{8} + ({ Obj d (9); co_await Aw{10}; }); 11; });
  trn ("s", s);
  co_return ({ Obj e (12); co_await Aw{13}; });
}
gen g2 () {
  // co_return in a statement-expression in a statement without awaits.
  int r = ({ Obj b (4); if (gc) co_return 5; 6; });
  trn ("r", r);
  co_return 0;
}
struct R { int a[3] = {1, 2, 3}; const int *begin () const { return a; } const int *end () const { return a + 3; } };
task g3 () {
  for (int x : ({ Obj a (1); co_await Aw{2}; R{}; }))
    trn ("x", x);
  auto l = [] () -> task { int v = ({ Obj z (5); co_await Aw{6}; }); trn ("lv", v); co_return; };
  l ().h.destroy ();
  co_return;
}
static int fails;
static void check (const char *got, const char *expected)
{
  if (strcmp (got, expected))
    {
      printf ("got:      %s\nexpected: %s\n", got, expected);
      ++fails;
    }
}

int main ()
{
  static const char *const expected[2][2] = {
    { "c1 s1 d1 y2 s2 c4 d4 r9 c7 s3 c9 s4 d9 rv18 d7 ", "c4 d4 r6 rv0 " },
    { "c1 s1 d1 y2 s2 c4 rv5 d4 ", "c4 rv5 d4 " } };
  for (int i = 0; i < 2; ++i)
    {
      gc = i;
      trace_buf[0] = 0; await_count = 0; live = 0;
      gen g = g1 (); g.h.destroy ();
      if (live) trn ("LIVE", live);
      check (trace_buf, expected[i][0]);
      trace_buf[0] = 0; await_count = 0;
      g = g2 (); g.h.destroy ();
      if (live) trn ("LIVE", live);
      check (trace_buf, expected[i][1]);
    }
  check (run (g3, -1, -1), "c1 s1 d1 x1 x2 x3 c5 s2 d5 lv6 ret ret ");
  if (fails)
    abort ();
}
