// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Initialization of aggregates, arrays and initializer lists where the
// initializers contain await expressions (PR124729, PR124730, PR124731 and
// friends): the elements are initialized in order, the temporaries live to
// the end of the full expression, and everything that has been constructed is
// destroyed exactly once when an initializer throws or the coroutine is
// destroyed while it is suspended in the middle of the initialization.
#include <coroutine>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <new>
#include <vector>
#include <tuple>

static char buf[2048];
static void log (const char *s) { std::strcat (buf, s); std::strcat (buf, " "); }
static void logn (const char *s, int n) { char b[32]; std::snprintf (b, 32, "%s%d", s, n); log (b); }
static int live;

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

struct S {
  int v;
  S (int v = 0) : v (v) { ++live; logn ("+S", v); }
  S (const S &o) : v (o.v) { ++live; logn ("cS", v); }
  ~S () { --live; logn ("-S", v); }
};
struct T {  // a temporary helper
  int v;
  T (int v) : v (v) { ++live; logn ("+T", v); }
  T (const T &) = delete;
  ~T () { --live; logn ("-T", v); }
};
static int thrower = -1;
S make (int v) { logn ("mk", v); if (v == thrower) throw 1; return S (v); }
S from (const T &t) { return S (t.v); }
struct Aw {
  int id; bool susp;
  Aw (int id, bool susp = true) : id (id), susp (susp) { ++live; logn ("+A", id); }
  Aw (const Aw &) = delete;
  ~Aw () { --live; logn ("-A", id); }
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { logn ("s", id); return susp; }
  S await_resume () { logn ("r", id); if (id == thrower) throw 2; return S (id); }
};
struct AwI {
  int id;
  bool await_ready () { return false; }
  bool await_suspend (std::coroutine_handle<>) { logn ("s", id); return true; }
  int await_resume () { logn ("r", id); if (id == thrower) throw 2; return id; }
};

struct A { S a; S b; S c; };
struct N { S a; S b[2]; S c; };
struct P { int x; int y; };
struct Q { P p; S s; P q; };
struct D : S { S m; };
struct R { S a; const S &r; S c; };
struct I { S a; S b = S (40); S c = S (a.v + 50); };
int sum (std::initializer_list<S> l) { int r = 0; for (auto &s : l) r = r * 10 + s.v; return r; }
int suma (A a) { return a.a.v * 100 + a.b.v * 10 + a.c.v; }
int sumr (const A &a) { return a.a.v * 100 + a.b.v * 10 + a.c.v; }

#define BODY(N, ...) Task t##N (bool c) { (void) c; try { __VA_ARGS__; } catch (int e) { logn ("caught", e); } log ("|"); }

BODY (1, S arr[] = {co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", arr[0].v * 100 + arr[1].v * 10 + arr[2].v))
BODY (2, A x = {co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", suma (x)))
BODY (3, N x = {co_await Aw (1), {make (7), co_await Aw (2)}, make (8)}; logn ("v", x.a.v * 1000 + x.b[0].v * 100 + x.b[1].v * 10 + x.c.v))
BODY (4, int r = sum ({co_await Aw (1), make (7), co_await Aw (2)}); logn ("v", r))
BODY (5, S *p = new S[3]{co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", p[0].v * 100 + p[1].v * 10 + p[2].v); delete[] p)
BODY (6, int r = suma (A{co_await Aw (1), make (7), co_await Aw (2)}); logn ("v", r))
BODY (7, int r = sumr (A{co_await Aw (1), from (T (7)), co_await Aw (2)}); logn ("v", r))
BODY (8, A *p = new A{co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", suma (*p)); delete p)
BODY (9, S arr[5] = {co_await Aw (1), co_await Aw (2)}; logn ("v", arr[0].v * 100 + arr[1].v * 10 + arr[4].v))
BODY (10, Q x = {{co_await AwI{1}, co_await AwI{2}}, co_await Aw (3), {co_await AwI{4}, 5}}; logn ("v", x.p.x * 10000 + x.p.y * 1000 + x.s.v * 100 + x.q.x * 10 + x.q.y))
BODY (13, I x = {co_await Aw (1)}; logn ("v", x.a.v * 10000 + x.b.v * 100 + x.c.v))
BODY (14, int r = c ? suma (A{co_await Aw (1), make (7), co_await Aw (2)}) : suma (A{make (4), co_await Aw (5), make (6)}); logn ("v", r))
BODY (15, std::vector<S> v{co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", v[0].v * 100 + v[1].v * 10 + v[2].v))
BODY (16, auto l = [a = co_await Aw (1), b = make (7), cc = co_await Aw (2)] { return a.v * 100 + b.v * 10 + cc.v; }; logn ("v", l ()))
BODY (17, std::tuple<S, S, S> x{co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", std::get<0> (x).v * 100 + std::get<1> (x).v * 10 + std::get<2> (x).v))
BODY (18, S arr[2][2] = {{co_await Aw (1), make (7)}, {make (8), co_await Aw (2)}}; logn ("v", arr[0][0].v * 1000 + arr[0][1].v * 100 + arr[1][0].v * 10 + arr[1][1].v))
BODY (19, int arr[] = {co_await AwI{1}, make (7).v, co_await AwI{2}}; logn ("v", arr[0] * 100 + arr[1] * 10 + arr[2]))
BODY (20, for (int i = 0; i < 2; ++i) { A x = {co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", suma (x)); })
BODY (21, auto [x, y, z] = A{co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", x.v * 100 + y.v * 10 + z.v))
BODY (22, const A &x = A{co_await Aw (1), make (7), co_await Aw (2)}; logn ("v", suma (x)))
BODY (23, A x = {c ? co_await Aw (1) : make (4), make (7), c ? make (5) : co_await Aw (2)}; logn ("v", suma (x)))
BODY (24, A x (co_await Aw (1), make (7), co_await Aw (2)); logn ("v", suma (x)))
BODY (25, A x = {.a = co_await Aw (1), .b = make (7), .c = co_await Aw (2)}; logn ("v", suma (x)))
BODY (26, S arr[] = {co_await Aw (1, false), make (7), co_await Aw (2, false)}; logn ("v", arr[0].v * 100 + arr[1].v * 10 + arr[2].v))
BODY (27, int r = sum ({co_await Aw (1), make (7)}) + make (3).v + (co_await Aw (2)).v; logn ("v", r))
BODY (28, int r = suma (A{co_await Aw (1), make (7), make (8)}) + make (3).v + (co_await Aw (2)).v; logn ("v", r))
BODY (29, int r = sumr (A{co_await Aw (1), make (7), make (8)}) + sum ({make (3), co_await Aw (2)}); logn ("v", r))
BODY (30, S arr[2][2] = {{co_await Aw (1), make (7)}, {make (3), co_await Aw (2)}}; logn ("v", arr[0][0].v * 1000 + arr[0][1].v * 100 + arr[1][0].v * 10 + arr[1][1].v))
BODY (31, std::vector<S> v{co_await Aw (1), make (7)}; v.push_back (make (3)); int r = sum ({v[0], co_await Aw (2), v[2]}); logn ("v", r))
BODY (32, S arr[3] = {co_await Aw (1)}; int r = sum ({arr[0], make (3), co_await Aw (2)}); logn ("v", r))

typedef Task (*fn) (bool);
static fn fns[] = {t1, t2, t3, t4, t5, t6, t7, t8, t9, t10, t13, t14, t15, t16, t17, t18, t19, t20, t21, t22, t23, t24, t25, t26, t27, t28, t29, t30, t31, t32};

static const char *const expected[] = {
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 mk8 +S8 -A2 -A1 v1728 -S8 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 mk8 +S8 -A2 -A1 v1728 -S8 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 mk8 +S8 -A2 -A1 v1728 -S8 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 mk8 +S8 -A2 -A1 v1728 -S8 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 mk8 +S8 -A2 -A1 v1728 -S8 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 mk8 +S8 -A2 -A1 v1728 -S8 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 D -A2 -S7 -T7 -S1 -A1 ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 D -A2 -S7 -T7 -S1 -A1 ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 -A2 -S7 -T7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 -A2 -S7 -T7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 r1 +S1 +T7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -T7 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 +A2 s2 D -A2 -A1 -S1 ",
  "+A1 s1 r1 +S1 +A2 s2 D -A2 -A1 -S1 ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 -A2 -A1 -S1 caught2 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 -A2 -A1 -S1 caught2 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "+A1 s1 r1 +S1 +A2 s2 r2 +S2 +S0 +S0 +S0 -A2 -A1 v120 -S0 -S0 -S0 -S2 -S1 | ",
  "s1 r1 s2 r2 +A3 s3 r3 +S3 s4 r4 -A3 v12345 -S3 | ",
  "s1 r1 s2 r2 +A3 s3 r3 +S3 s4 r4 -A3 v12345 -S3 | ",
  "s1 D ",
  "s1 D ",
  "s1 r1 s2 D ",
  "s1 r1 s2 D ",
  "s1 r1 s2 r2 +A3 s3 D -A3 ",
  "s1 r1 s2 r2 +A3 s3 D -A3 ",
  "s1 r1 caught2 | ",
  "s1 r1 caught2 | ",
  "s1 r1 s2 r2 caught2 | ",
  "s1 r1 s2 r2 caught2 | ",
  "s1 r1 s2 r2 +A3 s3 r3 +S3 s4 r4 -A3 v12345 -S3 | ",
  "s1 r1 s2 r2 +A3 s3 r3 +S3 s4 r4 -A3 v12345 -S3 | ",
  "s1 r1 s2 r2 +A3 s3 r3 -A3 caught2 | ",
  "s1 r1 s2 r2 +A3 s3 r3 -A3 caught2 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "+A1 s1 r1 +S1 +S40 +S51 -A1 v14051 -S51 -S40 -S1 | ",
  "mk4 +S4 +A5 s5 r5 +S5 mk6 +S6 -S6 -S5 -S4 -A5 v456 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "mk4 +S4 +A5 s5 D -A5 -S4 ",
  "+A1 s1 D -A1 ",
  "mk4 +S4 +A5 s5 r5 +S5 mk6 +S6 -S6 -S5 -S4 -A5 v456 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "mk4 +S4 +A5 s5 r5 +S5 mk6 +S6 -S6 -S5 -S4 -A5 v456 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "mk4 +S4 +A5 s5 r5 +S5 mk6 +S6 -S6 -S5 -S4 -A5 v456 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "mk4 +S4 +A5 s5 r5 +S5 mk6 +S6 -S6 -S5 -S4 -A5 v456 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "mk4 +S4 +A5 s5 r5 +S5 mk6 +S6 -S6 -S5 -S4 -A5 v456 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "mk4 +S4 +A5 s5 r5 +S5 mk6 +S6 -S6 -S5 -S4 -A5 v456 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -S2 -S7 -S1 -A2 -A1 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS1 cS7 cS2 -S2 -S7 -S1 -A2 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS1 cS7 cS2 -S2 -S7 -S1 -A2 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS1 cS7 cS2 -S2 -S7 -S1 -A2 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS1 cS7 cS2 -S2 -S7 -S1 -A2 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS1 cS7 cS2 -S2 -S7 -S1 -A2 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS1 cS7 cS2 -S2 -S7 -S1 -A2 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS2 cS7 cS1 -S2 -A2 -S7 -S1 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS2 cS7 cS1 -S2 -A2 -S7 -S1 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS2 cS7 cS1 -S2 -A2 -S7 -S1 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS2 cS7 cS1 -S2 -A2 -S7 -S1 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS2 cS7 cS1 -S2 -A2 -S7 -S1 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 cS2 cS7 cS1 -S2 -A2 -S7 -S1 -A1 v172 -S1 -S7 -S2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 +S2 -A2 -A1 v1782 -S2 -S8 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 +S2 -A2 -A1 v1782 -S2 -S8 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 D -A2 -S8 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 D -A2 -S8 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 +S2 -A2 -A1 v1782 -S2 -S8 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 +S2 -A2 -A1 v1782 -S2 -S8 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 -A2 -S8 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 -A2 -S8 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 +S2 -A2 -A1 v1782 -S2 -S8 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 +A2 s2 r2 +S2 -A2 -A1 v1782 -S2 -S8 -S7 -S1 | ",
  "s1 r1 mk7 +S7 s2 r2 -S7 v172 | ",
  "s1 r1 mk7 +S7 s2 r2 -S7 v172 | ",
  "s1 D ",
  "s1 D ",
  "s1 r1 mk7 +S7 s2 D -S7 ",
  "s1 r1 mk7 +S7 s2 D -S7 ",
  "s1 r1 mk7 +S7 s2 r2 -S7 v172 | ",
  "s1 r1 mk7 +S7 s2 r2 -S7 v172 | ",
  "s1 r1 caught2 | ",
  "s1 r1 caught2 | ",
  "s1 r1 mk7 +S7 s2 r2 -S7 caught2 | ",
  "s1 r1 mk7 +S7 s2 r2 -S7 caught2 | ",
  "s1 r1 mk7 caught1 | ",
  "s1 r1 mk7 caught1 | ",
  "s1 r1 mk7 +S7 s2 r2 -S7 v172 | ",
  "s1 r1 mk7 +S7 s2 r2 -S7 v172 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 +A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 +A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 +A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 +A1 s1 D -A1 ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 +A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 +A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "mk4 +S4 mk7 +S7 +A2 s2 r2 +S2 -A2 cS4 cS7 cS2 v472 -S2 -S7 -S4 -S2 -S7 -S4 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk5 +S5 -A1 cS1 cS7 cS5 v175 -S5 -S7 -S1 -S5 -S7 -S1 | ",
  "mk4 +S4 mk7 +S7 +A2 s2 D -A2 -S7 -S4 ",
  "+A1 s1 D -A1 ",
  "mk4 +S4 mk7 +S7 +A2 s2 r2 +S2 -A2 cS4 cS7 cS2 v472 -S2 -S7 -S4 -S2 -S7 -S4 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk5 +S5 -A1 cS1 cS7 cS5 v175 -S5 -S7 -S1 -S5 -S7 -S1 | ",
  "mk4 +S4 mk7 +S7 +A2 s2 r2 +S2 -A2 cS4 cS7 cS2 v472 -S2 -S7 -S4 -S2 -S7 -S4 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk5 +S5 -A1 cS1 cS7 cS5 v175 -S5 -S7 -S1 -S5 -S7 -S1 | ",
  "mk4 +S4 mk7 +S7 +A2 s2 r2 +S2 -A2 cS4 cS7 cS2 v472 -S2 -S7 -S4 -S2 -S7 -S4 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "mk4 +S4 mk7 +S7 +A2 s2 r2 -A2 -S7 -S4 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk5 +S5 -A1 cS1 cS7 cS5 v175 -S5 -S7 -S1 -S5 -S7 -S1 | ",
  "mk4 +S4 mk7 -S4 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "mk4 +S4 mk7 +S7 +A2 s2 r2 +S2 -A2 cS4 cS7 cS2 v472 -S2 -S7 -S4 -S2 -S7 -S4 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk5 +S5 -A1 cS1 cS7 cS5 v175 -S5 -S7 -S1 -S5 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 D -A2 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 cS1 cS7 cS2 v172 -S2 -S7 -S1 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 -A2 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 +A2 s2 r2 +S2 -A2 -A1 v172 -S2 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S7 -S1 -A1 v22 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S7 -S1 -A1 v22 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 D -A2 -S3 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 D -A2 -S3 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S7 -S1 -A1 v22 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S7 -S1 -A1 v22 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 -A2 -S3 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 -A2 -S3 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 -S7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 -S7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S8 -S7 -S1 -A1 v183 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S8 -S7 -S1 -A1 v183 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 D -A2 -S3 -S8 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 D -A2 -S3 -S8 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S8 -S7 -S1 -A1 v183 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -A2 -S3 -S8 -S7 -S1 -A1 v183 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 -A2 -S3 -S8 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 -A2 -S3 -S8 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 -S8 -S7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 -S8 -S7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -A2 -S8 -S7 -S1 -A1 v210 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -A2 -S8 -S7 -S1 -A1 v210 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 D -A2 -S3 -S8 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 D -A2 -S3 -S8 -S7 -S1 -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -A2 -S8 -S7 -S1 -A1 v210 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -A2 -S8 -S7 -S1 -A1 v210 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 -A2 -S3 -S8 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 +S3 +A2 s2 r2 -A2 -S3 -S8 -S7 -S1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 -S8 -S7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk8 +S8 mk3 -S8 -S7 -S1 -A1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -A2 -A1 v1732 -S2 -S3 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -A2 -A1 v1732 -S2 -S3 -S7 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 D -A2 -S3 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 D -A2 -S3 -A1 -S7 -S1 ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -A2 -A1 v1732 -S2 -S3 -S7 -S1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 +S2 -A2 -A1 v1732 -S2 -S3 -S7 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 -A2 -S3 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 +S3 +A2 s2 r2 -A2 -S3 -A1 -S7 -S1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 -A1 -S7 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 mk3 -A1 -S7 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 r2 +S2 cS3 -S3 -S2 -S1 -A2 v123 -S1 -S7 -S3 | ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 r2 +S2 cS3 -S3 -S2 -S1 -A2 v123 -S1 -S7 -S3 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 D -A2 -S1 -S1 -S7 -S3 ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 D -A2 -S1 -S1 -S7 -S3 ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 r2 +S2 cS3 -S3 -S2 -S1 -A2 v123 -S1 -S7 -S3 | ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 r2 +S2 cS3 -S3 -S2 -S1 -A2 v123 -S1 -S7 -S3 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 r2 -A2 -S1 -S1 -S7 -S3 caught2 | ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 +S3 cS3 cS1 cS7 -S1 -S7 -S3 cS1 +A2 s2 r2 -A2 -S1 -S1 -S7 -S3 caught2 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 -A1 -S1 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 -S1 -S7 caught1 | ",
  "+A1 s1 r1 +S1 mk7 +S7 cS1 cS7 -S7 -S1 -A1 mk3 -S1 -S7 caught1 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -S1 -A2 v132 -S0 -S0 -S1 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -S1 -A2 v132 -S0 -S0 -S1 | ",
  "+A1 s1 D -A1 ",
  "+A1 s1 D -A1 ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 D -A2 -S3 -S1 -S0 -S0 -S1 ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 D -A2 -S3 -S1 -S0 -S0 -S1 ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -S1 -A2 v132 -S0 -S0 -S1 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -S1 -A2 v132 -S0 -S0 -S1 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 -A1 caught2 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 -A2 -S3 -S1 -S0 -S0 -S1 caught2 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 -A2 -S3 -S1 -S0 -S0 -S1 caught2 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -S1 -A2 v132 -S0 -S0 -S1 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 +S3 +A2 s2 r2 +S2 -S2 -S3 -S1 -A2 v132 -S0 -S0 -S1 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 -S1 -S0 -S0 -S1 caught1 | ",
  "+A1 s1 r1 +S1 +S0 +S0 -A1 cS1 mk3 -S1 -S0 -S0 -S1 caught1 | ",
};

int main ()
{
  unsigned n = 0;
  for (unsigned i = 0; i < sizeof (fns) / sizeof (fns[0]); ++i)
    // mode 0: run to completion; 1..3: destroy after N - 1 resumes;
    // 10+: the id of the thing that throws.
    for (int mode : {0, 1, 2, 3, 11, 12, 17, 13})
      for (int c = 0; c < 2; ++c, ++n)
	{
	  buf[0] = 0; live = 0;
	  thrower = mode >= 10 ? mode - 10 : -1;
	  int nres = (mode >= 1 && mode <= 3) ? mode - 1 : 99;
	  Task t = fns[i] (c);
	  while (!t.h.done () && nres-- > 0) t.h.resume ();
	  if (!t.h.done ()) log ("D");
	  t.h.destroy ();
	  if (live != 0 || std::strcmp (buf, expected[n]) != 0)
	    {
	      std::fprintf (stderr, "case %u mode %d c %d live=%d:\n  got      %s\n  expected %s\n",
			    i, mode, c, live, buf, expected[n]);
	      __builtin_abort ();
	    }
	}
  return 0;
}
