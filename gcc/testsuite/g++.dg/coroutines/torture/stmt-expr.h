// Common code for the stmt-expr-*.C tests.  Each test case is a function
// body BODY written in terms of AW (n), an await expression with the value N,
// AWO (n), an await expression that gives an Obj, AWAW (e), co_await E, and
// RET, a return statement.  CORO makes a coroutine from it, and a regular
// function in which the await expressions are replaced by calls that trace
// the same events; CHECK verifies that the coroutine gives the same trace as
// the regular function (also when the Nth await expression throws), and that
// no Obj is left alive when the coroutine is destroyed while it is suspended
// at each of its suspension points.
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

static int p_aw (int v) {
  ++await_count; trn ("s", await_count);
  if (await_count == throw_at) { tr ("throw"); throw 1; }
  return v;
}
static Obj p_awo (int v) {
  ++await_count; trn ("s", await_count);
  if (await_count == throw_at) { tr ("throw"); throw 1; }
  return Obj (v);
}
static int p_aw_aw (Aw a) { return p_aw (a.v); }

static int use (Obj o) { trn ("use", o.v); return o.v; }
static int use2 (int a, int b) { trn ("use2_", a * 100 + b); return a + b; }
struct Pair { Obj a; Obj b; };
struct IPair { int a; int b; };

#define CORO(NAME) \
  task NAME##_c () { \
    BODY (C_AW, C_AWO, C_AWAW, C_RET) \
    co_return; \
  } \
  void NAME##_p () { \
    BODY (p_aw, p_awo, p_aw_aw, P_RET) \
    tr ("ret"); \
  }

#define C_AW(n) (co_await Aw{n})
#define C_AWO(n) (co_await ObjAw{n})
#define C_AWAW(e) (co_await (e))
#define C_RET co_return
#define P_RET do { tr ("ret"); return; } while (0)

template <typename F>
static const char *run_plain (F f, int thr)
{
  trace_buf[0] = 0; await_count = 0; suspend_at = -1; throw_at = thr; live = 0;
  try { f (); } catch (...) { tr ("caught"); }
  if (live) trn ("LIVE", live);
  return trace_buf;
}

static int failures;
#define CHECK(NAME, N) \
  do { \
    static char ref[8192]; \
    for (int i = 0; i <= (N); ++i) { \
      strcpy (ref, run_plain (NAME##_p, i ? i : -1)); \
      const char *got = run (NAME##_c, -1, i ? i : -1); \
      if (strcmp (ref, got)) { \
        ++failures; \
        printf ("%s throw%d MISMATCH\n  gcc-plain: %s\n  coro:      %s\n", #NAME, i, ref, got); \
      } \
    } \
    for (int i = 1; i <= (N); ++i) { \
      const char *got = run (NAME##_c, i, -1); \
      if (strstr (got, "LIVE")) { \
        ++failures; \
        printf ("%s susp%d: %s\n", #NAME, i, got); \
      } \
    } \
  } while (0)
