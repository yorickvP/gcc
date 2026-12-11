// { dg-do run }
// The enumerators of an enumeration that is local to a coroutine are in the
// list of the variables of their block; we must not change their context to
// the actor function like we do for the variables, it is the enumeration.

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

int res[4];

task
f (int x)
{
  enum Outer { O1 = 5, O2 };
  {
    enum State { A, B, C };
    enum class Scoped { X = 10, Y };
    State s = A;
    Scoped t = Scoped::X;
    co_await std::suspend_always{};
    if (x)
      {
	s = B;
	t = Scoped::Y;
      }
    if (s == B)
      res[0] = C;
    else
      res[0] = A;
    res[1] = (int) t;
    co_await std::suspend_always{};
    res[2] = s == B ? O2 : O1;
  }
  {
    /* No suspension point in this block.  */
    enum { P = 20, Q };
    res[3] = x ? Q : P;
  }
}

static void
run (int x, int r0, int r1, int r2, int r3)
{
  task t = f (x);
  while (!t.h.done ())
    t.h.resume ();
  t.h.destroy ();
  if (res[0] != r0 || res[1] != r1 || res[2] != r2 || res[3] != r3)
    __builtin_abort ();
}

int
main ()
{
  run (0, 0, 10, 5, 20);
  run (1, 2, 11, 6, 21);
}
