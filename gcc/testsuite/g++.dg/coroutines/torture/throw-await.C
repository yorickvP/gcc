// { dg-do run }
// A throw-expression with an await in its operand.  The exception object is
// allocated before the operand is evaluated; it has to be freed when the
// evaluation throws or when the coroutine is destroyed while it is suspended
// there, but not when the object is thrown.

#include <coroutine>

static int live;

struct T
{
  int v;
  T (int x) : v (x) { ++live; }
  T (const T &o) : v (o.v) { ++live; }
  ~T () { --live; }
};

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () noexcept { __builtin_abort (); }
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

struct Ex { int id; };

struct X
{
  T t;
  int id;
  X (int i) : t (i), id (i) {}
  X (const T &a, int i) : t (a), id (a.v + i) {}
};

struct aw
{
  int v;
  bool thr;
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) {}
  int await_resume ()
  {
    if (thr)
      throw Ex{100 + v};
    return v;
  }
};

int c[14];

task
f (int p)
{
  { try { throw Ex{co_await aw{1, false}}; } catch (Ex &ex) { c[0] = ex.id; } }
  { try { throw Ex{co_await aw{2, true}}; } catch (Ex &ex) { c[1] = ex.id; } }
  { try { throw X (co_await aw{3, false}); } catch (X &x) { c[2] = x.id; } }
  {
    try { throw X (T (10), co_await aw{4, false}); }
    catch (X &x) { c[3] = x.id; }
  }
  {
    try { throw X (T (10), co_await aw{5, true}); }
    catch (X &x) { c[4] = -1; }
    catch (Ex &ex) { c[4] = ex.id; }
  }
  {
    try { c[5] = (co_await aw{6, false}) ? throw Ex{7} : 0; }
    catch (Ex &ex) { c[5] = ex.id; }
  }
  {
    try { c[6] = p ? throw Ex{co_await aw{8, false}} : 0; }
    catch (Ex &ex) { c[6] = ex.id; }
  }
  {
    try { c[7] = !p ? throw Ex{co_await aw{9, false}} : 5; }
    catch (Ex &ex) { c[7] = ex.id; }
  }
  {
    try { c[8] = p ? throw X (T (20), co_await aw{10, true}) : 0; }
    catch (X &x) { c[8] = -1; }
    catch (Ex &ex) { c[8] = ex.id; }
  }
  {
    try { throw Ex{co_await aw{11, false} + co_await aw{12, false}}; }
    catch (Ex &ex) { c[9] = ex.id; }
  }
  {
    try
      {
	try { throw Ex{co_await aw{13, false}}; }
	catch (Ex &ex) { c[10] = ex.id; throw; }
      }
    catch (Ex &ex) { c[10] += ex.id; }
  }
  { try { throw X (co_await aw{14, false}); } catch (X x) { c[11] = x.id; } }
  for (int i = 0; i < 3; i++)
    {
      try { throw Ex{co_await aw{20 + i, i == 1}}; }
      catch (Ex &ex) { c[12] += ex.id; }
    }
}

task
g ()
{
  try { throw X (T (30), co_await aw{40, false}); }
  catch (X &x) { c[13] = x.id; }
}

int
main ()
{
  static const int expected[14]
    = { 1, 102, 3, 14, 105, 7, 8, 5, 110, 23, 26, 14, 163, 0 };
  task t = f (1);
  int n = 0;
  while (!t.h.done ())
    {
      t.h.resume ();
      n++;
    }
  t.h.destroy ();
  if (n != 15 || live != 0)
    __builtin_abort ();

  /* Destroyed while it is suspended in the operand.  */
  task u = g ();
  if (live != 1 || u.h.done ())
    __builtin_abort ();
  u.h.destroy ();
  if (live != 0)
    __builtin_abort ();

  for (int i = 0; i < 14; i++)
    if (c[i] != expected[i])
      __builtin_abort ();
}
