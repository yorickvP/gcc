// { dg-do run }
// PR124720: variables and members that were initialized by a statement are
// destroyed when the destructor of one of its temporaries throws; also when
// the initializer is a conditional, a comma expression or a braced list.
#include <coroutine>
#include <cstdio>
static int ctor, dtor;
struct S {
  int v;
  S (int v = 0) : v (v) { ctor++; }
  S (const S &o) : v (o.v) { ctor++; }
  ~S () { dtor++; }
};
struct Task {
  struct promise_type {
    Task get_return_object () { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
  std::coroutine_handle<promise_type> h;
};
static std::coroutine_handle<> pending;
struct Tmp { int id; bool thr; Tmp (int id, bool thr = true) : id (id), thr (thr) { ctor++; }
  ~Tmp () noexcept (false) { dtor++; if (thr) throw id; } };
struct Aw {
  bool ready; int v;
  bool await_ready () { return ready; }
  void await_suspend (std::coroutine_handle<> h) { pending = h; }
  S await_resume () { return S{v}; }
};
Aw mk (const Tmp &t, bool ready = true) { return {ready, t.id}; }
S ms (const Tmp &t) { return S{t.id}; }
int stage, fail;
volatile int one = 1, zero = 0;
#define CHK(n) do { if (ctor != dtor) { fprintf (stderr, "case %d: ctor=%d dtor=%d\n", n, ctor, dtor); fail = 1; } ctor = dtor = 0; } while (0)
Task f ()
{
  try { S v = one ? co_await mk (Tmp{1}) : S{2}; stage = -1; } catch (int i) { stage = i; }
  CHK (1);
  try { S v = zero ? co_await mk (Tmp{1}) : ms (Tmp{2}); stage = -1; } catch (int i) { stage = i; }
  CHK (2);
  try { S v = one ? co_await mk (Tmp{1}, false) : ms (Tmp{2}); stage = -1; } catch (int i) { stage = i; }
  CHK (3);
  try { S v = (co_await mk (Tmp{1, false}, false), co_await mk (Tmp{3}, false)); stage = -1; } catch (int i) { stage = i; }
  CHK (4);
  try { S v = co_await mk (Tmp{5, false}, false); stage += 100; } catch (int i) { stage = i; }
  CHK (5);
  try { struct P { S a; S b; }; P v = { co_await mk (Tmp{6, false}, false), co_await mk (Tmp{7}, false) }; stage = -1; } catch (int i) { stage = i; }
  CHK (6);
  try { S v = one ? (zero ? S{1} : co_await mk (Tmp{8}, false)) : ms (Tmp{2}); stage = -1; } catch (int i) { stage = i; }
  CHK (7);
  stage = 1000;
  // destroyed while suspended, before v is initialized
  S v = one ? co_await mk (Tmp{9}, false) : ms (Tmp{2});
  stage = -1;
}
int main ()
{
  Task t = f ();
  while (pending && !t.h.done () && stage != 1000) { auto h = pending; pending = nullptr; h.resume (); }
  if (stage != 1000) { fprintf (stderr, "stage %d\n", stage); return 1; }
  try { t.h.destroy (); } catch (int i) { if (i != 9) fail = 1; }
  CHK (8);
  return fail;
}
