// { dg-do run }
// Check the lifetime of temporaries created in conditionally-evaluated parts
// of an expression that contains await-expressions: they are only created
// when the operand is evaluated, live until the end of the full-expression
// (including across suspensions) and are destroyed exactly once in reverse
// order of construction; also when the evaluation is terminated by an
// exception or by the destruction of the suspended coroutine.
// PR c++/101244, PR c++/102217, PR c++/123487.
#include <coroutine>
#include <cstdio>
#include <cstring>
#include <exception>

static char buf[1024];
static void log (const char *s) { std::strcat (buf, s); std::strcat (buf, " "); }

struct T {
  const char *n; int v;
  T (const char *n, int v = 1) : n (n), v (v) { char b[32]; std::snprintf (b, 32, "+%s", n); log (b); }
  T (const T &) = delete;
  ~T () { char b[32]; std::snprintf (b, 32, "-%s", n); log (b); }
};
int use (const T &t) { char b[32]; std::snprintf (b, 32, "u%s", t.n); log (b); return t.v; }
const T &pass (const T &t) { return t; }
int say (const char *s, int v) { log (s); return v; }

struct Task {
  struct promise_type {
    Task get_return_object () { return Task{std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { log ("EXC"); }
  };
  std::coroutine_handle<promise_type> h;
};

struct Aw {
  int id; bool susp; bool thr;
  Aw (int id, bool susp = false, bool thr = false) : id (id), susp (susp), thr (thr) { char b[32]; std::snprintf (b, 32, "+A%d", id); log (b); }
  ~Aw () { char b[32]; std::snprintf (b, 32, "-A%d", id); log (b); }
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { char b[32]; std::snprintf (b, 32, "s%d", id); log (b); return susp; }
  int await_resume () { char b[32]; std::snprintf (b, 32, "r%d", id); log (b); if (thr) throw 42; return id; }
};

// 1: temporaries in the taken arm live to the end of the full-expression.
Task t1 (bool c) { int r = (c ? use (T ("a")) + co_await Aw (1) : use (T ("b"))) + use (T ("z")); log ("|"); (void) r; }
// 2: short-circuit
Task t2 (bool c) { bool r = (c && use (T ("a")) && co_await Aw (1)) || use (T ("z")); log ("|"); (void) r; }
// 3: reference into a temporary from an arm is used after the conditional.
Task t3 (bool c) { int r = use (c ? pass (T ("a", co_await Aw (1))) : pass (T ("b", 7))); log ("|"); (void) r; }
// 4: destroyed while suspended in an arm.
Task t4 (bool c) { int r = use (T ("o")) + (c ? use (T ("a")) + co_await Aw (1, true) : 0) + use (T ("z")); log ("|"); (void) r; }
// 5: exception from await_resume in an arm.
Task t5 (bool c) { try { int r = use (T ("o")) + (c ? use (T ("a")) + co_await Aw (1, false, true) : 0) + use (T ("z")); (void) r; } catch (int) { log ("caught"); } log ("|"); }
// 6: nested conditionals, in a loop (guards must be reset).
Task t6 () { for (int i = 0; i < 3; ++i) { int r = (i > 0 ? (i > 1 ? use (T ("a")) + co_await Aw (1) : use (T ("b")) + co_await Aw (2)) : use (T ("c"))); (void) r; log ("|"); } }
// 7: class prvalue conditional with await.
struct V { int v; V (int v) : v (v) { log ("+V"); } V (const V &) = delete; ~V () { log ("-V"); } };
struct AwV { bool await_ready () { return true; } void await_suspend (std::coroutine_handle<>) {} V await_resume () { log ("rV"); return V (5); } };
Task t7 (bool c) { V v = c ? co_await AwV () : V (9); log ("|"); (void) v; }
int takev (V v) { return v.v; }
Task t8 (bool c) { int r = takev (c ? co_await AwV () : V (9)) + use (T ("z")); log ("|"); (void) r; }
// 9: while condition with temporaries.
Task t9 () { int n = 0; while (use (T ("w")) && n < 2 && co_await Aw (n + 1)) { ++n; log ("body"); } log ("|"); }
// 10: co_await operand is a conditional of temporaries.
Task t10 (bool c) { int r = co_await (c ? Aw (1) : Aw (2)); log ("|"); (void) r; }

static int errors;

template <class F>
static void
run (const char *name, F f, const char *expect, bool destroy = false)
{
  buf[0] = 0;
  Task t = f ();
  if (destroy)
    log ("D");
  t.h.destroy ();
  if (std::strcmp (buf, expect) != 0)
    {
      std::printf ("%s: got '%s' expected '%s'\n", name, buf, expect);
      ++errors;
    }
}

int
main ()
{
  run ("t1(1)", [] { return t1 (true); },
       "+a ua +A1 s1 r1 +z uz -z -A1 -a | ");
  run ("t1(0)", [] { return t1 (false); },
       "+b ub +z uz -z -b | ");
  run ("t2(1)", [] { return t2 (true); },
       "+a ua +A1 s1 r1 -A1 -a | ");
  run ("t2(0)", [] { return t2 (false); },
       "+z uz -z | ");
  run ("t3(1)", [] { return t3 (true); },
       "+A1 s1 r1 +a ua -a -A1 | ");
  run ("t3(0)", [] { return t3 (false); },
       "+b ub -b | ");
  run ("t4(1)", [] { return t4 (true); },
       "+o uo +a ua +A1 s1 D -A1 -a -o ", true);
  run ("t4(0)", [] { return t4 (false); },
       "+o uo +z uz -z -o | ");
  run ("t5(1)", [] { return t5 (true); },
       "+o uo +a ua +A1 s1 r1 -A1 -a -o caught | ");
  run ("t5(0)", [] { return t5 (false); },
       "+o uo +z uz -z -o | ");
  run ("t6", [] { return t6 (); },
       "+c uc -c | +b ub +A2 s2 r2 -A2 -b | +a ua +A1 s1 r1 -A1 -a | ");
  run ("t7(1)", [] { return t7 (true); },
       "rV +V | -V ");
  run ("t7(0)", [] { return t7 (false); },
       "+V | -V ");
  run ("t8(1)", [] { return t8 (true); },
       "rV +V +z uz -z -V | ");
  run ("t8(0)", [] { return t8 (false); },
       "+V +z uz -z -V | ");
  run ("t9", [] { return t9 (); },
       "+w uw +A1 s1 r1 -A1 -w body +w uw +A2 s2 r2 -A2 -w body +w uw -w | ");
  run ("t10(1)", [] { return t10 (true); },
       "+A1 s1 r1 -A1 | ");
  run ("t10(0)", [] { return t10 (false); },
       "+A2 s2 r2 -A2 | ");
  if (errors)
    __builtin_abort ();
}
