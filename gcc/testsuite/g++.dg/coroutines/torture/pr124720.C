// { dg-do run }
// PR124720: when the destructor of a temporary throws at the end of the
// statement that initialized a variable, the variable has to be destroyed.
#include <coroutine>

static int ctor, dtor;
struct S {
  S () { ctor++; }
  S (const S &) { ctor++; }
  ~S () { dtor++; }
};

struct Task {
  struct promise_type {
    Task get_return_object ()
    { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
  std::coroutine_handle<promise_type> h;
};

struct Awaiter {
  bool ready;
  bool await_ready () { return ready; }
  void await_suspend (std::coroutine_handle<>) {}
  S await_resume () { return S{}; }
  ~Awaiter () noexcept (false) { throw 0; }
};

struct Tmp {
  ~Tmp () noexcept (false) { throw 1; }
};
struct Quiet {
  bool await_ready () { return true; }
  void await_suspend (std::coroutine_handle<>) {}
  S await_resume () { return S{}; }
};
Quiet mk (const Tmp &) { return {}; }

int stage;

/* The awaiter is the temporary that throws.  */
Task
f1 ()
{
  try
    {
      co_await Awaiter{true};
    }
  catch (...) {}
  if (ctor != 1 || dtor != 1)
    __builtin_abort ();
  try
    {
      auto v = co_await Awaiter{true};
    }
  catch (...) {}
  if (ctor != 2 || dtor != 2)
    __builtin_abort ();
  stage = 1;
}

/* Likewise, for another temporary.  */
Task
f2 ()
{
  try
    {
      auto v = co_await mk (Tmp{});
    }
  catch (...) {}
  if (ctor != 1 || dtor != 1)
    __builtin_abort ();
  stage = 2;
}

/* When the coroutine is destroyed before the variable is initialized, there
   is nothing more to clean up.  */
Task
f3 ()
{
  auto v = co_await Awaiter{false};
  stage = -1;
}

int
main ()
{
  Task t = f1 ();
  if (stage != 1)
    __builtin_abort ();
  t.h.destroy ();

  ctor = dtor = 0;
  t = f2 ();
  if (stage != 2)
    __builtin_abort ();
  t.h.destroy ();

  ctor = dtor = 0;
  t = f3 ();
  try
    {
      t.h.destroy ();
    }
  catch (...) {}
  if (stage != 2 || ctor != 0 || dtor != 0)
    __builtin_abort ();
}
