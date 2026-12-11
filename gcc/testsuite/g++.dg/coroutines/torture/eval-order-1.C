// { dg-do run }
// Check that expressions containing await-expressions are evaluated in the
// order required by the language, that each await-expression is evaluated
// indivisibly with respect to the rest of the full-expression, and that
// conditionally evaluated operands are only evaluated when selected.
// PR c++/97452, PR c++/101027, PR c++/101244.

#include <coroutine>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static char buf[512];

static void
note (const char *s)
{
  std::strcat (buf, s);
  std::strcat (buf, " ");
}

static int
say (const char *s, int v = 0)
{
  note (s);
  return v;
}

struct Tag {
  struct promise_type {
    Tag get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { std::abort (); }
  };
};

struct Aw {
  int id;
  bool await_ready ()
    { char b[16]; std::snprintf (b, 16, "rdy%d", id); note (b); return false; }
  bool await_suspend (std::coroutine_handle<>)
    { char b[16]; std::snprintf (b, 16, "sus%d", id); note (b); return false; }
  int await_resume ()
    { char b[16]; std::snprintf (b, 16, "res%d", id); note (b); return id; }
};

#define A1 "rdy1 sus1 res1 "
#define A2 "rdy2 sus2 res2 "

struct S { int a, b, c; };
static int arr[8];
static int add (int a, int b) { return a + b; }
static int id (int x) { return x; }
static int result;

// The operands are unsequenced, but the awaits must not be interleaved.
Tag c1 () { result = co_await Aw{1} + co_await Aw{2}; }
// Indeterminately sequenced.
Tag c2 () { result = add (co_await Aw{1}, co_await Aw{2}); }
Tag c3 () { result = id (co_await Aw{1}) + id (co_await Aw{2}); }
Tag c4 () { result = say ("lhs", 1) + co_await Aw{1}; }
Tag c5 () { result = add (say ("a1", 1), co_await Aw{1}); }
// Sequenced.
Tag s1 () { result = co_await Aw{1} << co_await Aw{2}; }
Tag s2 () { result = (say ("lhs"), co_await Aw{1}); }
Tag s3 () { S s{co_await Aw{1}, say ("mid", 5), co_await Aw{2}}; result = s.a + s.b + s.c; }
Tag s4 () { result = say ("lhs", 1) << co_await Aw{1}; }
Tag s5 () { result = arr[say ("idx", 1)] = co_await Aw{1}; }
Tag s6 () { result = (co_await Aw{1}, say ("rhs", 7)); }
Tag s7 () { int a[3] = {co_await Aw{1}, say ("mid", 5), co_await Aw{2}}; result = a[0] + a[1] + a[2]; }
Tag s8 () { result = 1 + (say ("lhs"), co_await Aw{1}); }
Tag s9 () { result = id ((say ("x"), co_await Aw{1})); }
Tag s10 () { result = (co_await Aw{1}, co_await Aw{2}); }
Tag s11 () { arr[co_await Aw{1}] = say ("rhs", 3); result = arr[1]; }
// Conditionally evaluated.
Tag k1 (int c) { result = say ("c", c) ? co_await Aw{1} : co_await Aw{2}; }
Tag k2 (int c) { result = say ("c", c) && co_await Aw{1}; }
Tag k3 (int c) { result = 0; while (say ("w", c) && co_await Aw{1}) { if (++result > 1) break; } }
Tag k4 (int c) { result = id (say ("c", c) ? co_await Aw{1} : co_await Aw{2}); }
Tag k5 (int c) { result = !(say ("c", c) && co_await Aw{1}); }
Tag k6 (int c) { result = say ("c", c) || co_await Aw{1}; }
Tag k7 (int c) { result = 0; if (say ("c", c) && co_await Aw{1}) result = 5; }
Tag k8 (int c) { result = 0; for (int i = 0; say ("f", c) && co_await Aw{1}; ++i) { if (++result > 1) break; } }
Tag k9 (int c) { result = 0; do { if (++result > 2) break; } while (say ("d", c) && co_await Aw{1}); }
Tag k10 (int c) { result = 0; switch (say ("c", c) ? co_await Aw{1} : 7) { case 7: result = 7; break; default: result = 1; break; } }
Tag k11 (int c) { result = 3; result += say ("c", c) ? co_await Aw{1} : 7; }
Tag k12 (int c) { result = say ("a", 1) && say ("c", c) && co_await Aw{1}; }
Tag k13 (int c) { result = (say ("a", 1) && co_await Aw{1}) + (say ("b", c) && co_await Aw{2}); }
Tag k14 (int c) { result = id (id (say ("c", c) ? id (co_await Aw{1}) : 7) + 1); }

static int errors;

static void
check (const char *name, int expect_result, const char *e1,
       const char *e2 = nullptr)
{
  if (result != expect_result
      || (std::strcmp (buf, e1) != 0 && (!e2 || std::strcmp (buf, e2) != 0)))
    {
      std::printf ("%s: result %d (expected %d) order '%s' (expected '%s')\n",
		   name, result, expect_result, buf, e1);
      ++errors;
    }
}

#define RUN(CALL, ...) \
  do { buf[0] = 0; result = -1; CALL; check (#CALL, __VA_ARGS__); } while (0)

int
main ()
{
  RUN (c1 (), 3, A1 A2, A2 A1);
  RUN (c2 (), 3, A1 A2, A2 A1);
  RUN (c3 (), 3, A1 A2, A2 A1);
  RUN (c4 (), 2, "lhs " A1, A1 "lhs ");
  RUN (c5 (), 2, "a1 " A1, A1 "a1 ");
  RUN (s1 (), 4, A1 A2);
  RUN (s2 (), 1, "lhs " A1);
  RUN (s3 (), 8, A1 "mid " A2);
  RUN (s4 (), 2, "lhs " A1);
  RUN (s5 (), 1, A1 "idx ");
  RUN (s6 (), 7, A1 "rhs ");
  RUN (s7 (), 8, A1 "mid " A2);
  RUN (s8 (), 2, "lhs " A1);
  RUN (s9 (), 1, "x " A1);
  RUN (s10 (), 2, A1 A2);
  RUN (s11 (), 3, "rhs " A1);
  RUN (k1 (1), 1, "c " A1);
  RUN (k1 (0), 2, "c " A2);
  RUN (k2 (1), 1, "c " A1);
  RUN (k2 (0), 0, "c ");
  RUN (k3 (1), 2, "w " A1 "w " A1);
  RUN (k3 (0), 0, "w ");
  RUN (k4 (1), 1, "c " A1);
  RUN (k4 (0), 2, "c " A2);
  RUN (k5 (1), 0, "c " A1);
  RUN (k5 (0), 1, "c ");
  RUN (k6 (1), 1, "c ");
  RUN (k6 (0), 1, "c " A1);
  RUN (k7 (1), 5, "c " A1);
  RUN (k7 (0), 0, "c ");
  RUN (k8 (1), 2, "f " A1 "f " A1);
  RUN (k8 (0), 0, "f ");
  RUN (k9 (1), 3, "d " A1 "d " A1);
  RUN (k9 (0), 1, "d ");
  RUN (k10 (1), 1, "c " A1);
  RUN (k10 (0), 7, "c ");
  RUN (k11 (1), 4, "c " A1);
  RUN (k11 (0), 10, "c ");
  RUN (k12 (1), 1, "a c " A1);
  RUN (k12 (0), 0, "a c ");
  RUN (k13 (1), 2, "a " A1 "b " A2);
  RUN (k13 (0), 1, "a " A1 "b ");
  RUN (k14 (1), 2, "c " A1);
  RUN (k14 (0), 8, "c ");
  if (errors)
    std::abort ();
}
