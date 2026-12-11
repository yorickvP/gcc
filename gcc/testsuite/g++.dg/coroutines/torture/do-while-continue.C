// { dg-do run }
// A continue statement in a do-while loop whose condition contains an
// await expression has to evaluate the condition.

#include <coroutine>

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () { __builtin_abort (); }
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

static int awaits;

struct sus
{
  bool v;
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) { ++awaits; }
  bool await_resume () { return v; }
};

static int outer, whole, inner, nested, nested_whole, in_switch;

task
f ()
{
  int j = 0;
  do
    {
      if (++outer > 100)
	__builtin_abort ();
      if (j == 1)
	continue;
      /* These belong to other loops.  */
      for (int k = 0; k < 3; k++)
	{
	  if (k == 1)
	    continue;
	  ++inner;
	}
      int m = 0;
      do
	{
	  if (++nested > 100)
	    __builtin_abort ();
	  if (m == 0)
	    continue;
	  ++nested_whole;
	}
      while (co_await sus{++m < 2});
      /* This one does not.  */
      switch (j)
	{
	case 2:
	  ++in_switch;
	  continue;
	default:
	  break;
	}
      ++whole;
    }
  while (co_await sus{++j < 4});
}

int
main ()
{
  task t = f ();
  int resumes = 0;
  while (!t.h.done ())
    {
      if (++resumes > 100)
	__builtin_abort ();
      t.h.resume ();
    }
  t.h.destroy ();
  /* j = 0 and 3 run the whole body, j = 1 and 2 continue.  */
  if (outer != 4 || whole != 2 || inner != 6 || in_switch != 1)
    __builtin_abort ();
  /* For j = 0, 2 and 3: m = 0 continues, m = 1 does not.  */
  if (nested != 6 || nested_whole != 3)
    __builtin_abort ();
  if (awaits != 10 || resumes != 10)
    __builtin_abort ();
}
