// { dg-do run }
// A conditional expression with an integer type where one arm is a
// comparison and the other is a constant is folded to a short-circuit
// expression with that type (rather than bool); that has to survive being
// turned back into a conditional when the comparison contains an await.

#include <coroutine>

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
    void unhandled_exception () noexcept {}
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

struct aw
{
  int v;
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) {}
  int await_resume () { return v; }
};

int res[8];

__attribute__ ((noinline)) int id (int x) { return x; }

task
f (int p, int x, int *res)
{
  int r = p ? (co_await aw{2} == x) : 0;
  res[0] = r;
  long q = p ? (co_await aw{3} < x) : 0L;
  res[1] = q;
  res[2] = (p ? (co_await aw{3} != x) : 0) + 10;
  res[3] = p ? 1 : (co_await aw{2} == x);
  unsigned char c = p ? (co_await aw{2} >= x) : 0;
  res[4] = c;
  res[5] = id (p ? (co_await aw{5} > x) : 0);
  res[6] = (p ? (co_await aw{2} == x) : 0) ? 20 : 30;
  res[7] = p ? (co_await aw{2} == x && co_await aw{1} != x) : 0;
}

int
main ()
{
  static const int expected[2][8] = {
    { 0, 0, 10, 1, 0, 0, 30, 0 },
    { 1, 0, 11, 1, 1, 1, 20, 1 }
  };
  static const int resumes[2] = { 1, 8 };
  for (int p = 0; p < 2; p++)
    {
      int res[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
      task t = f (p, 2, res);
      int n = 0;
      while (!t.h.done ())
	{
	  t.h.resume ();
	  n++;
	}
      t.h.destroy ();
      for (int i = 0; i < 8; i++)
	if (res[i] != expected[p][i])
	  __builtin_abort ();
      if (n != resumes[p])
	__builtin_abort ();
    }
}
