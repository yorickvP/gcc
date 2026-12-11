// PR c++/122857
// { dg-do run }
// The promise and awaiter members that the coroutine transformation calls
// can be data members, as long as the call expressions are valid: pointers
// to functions or objects with an operator ().

#include <coroutine>

int got, yielded, transformed, ready_calls, susp_calls, resume_calls;
int final_calls;

void store (int v) { got += v; }

struct aw {
  struct R {
    bool operator() () const noexcept { ++ready_calls; return false; }
  };
  struct S {
    bool operator() (std::coroutine_handle<>) const noexcept
    {
      ++susp_calls;
      return false;
    }
  };
  static int res () noexcept { return ++resume_calls; }
  R await_ready;
  S await_suspend;
  int (*await_resume) () noexcept = res;
};

struct final_aw {
  static bool ready () noexcept { ++final_calls; return true; }
  static void suspend (std::coroutine_handle<>) noexcept {}
  static void resume () noexcept { ++final_calls; }
  bool (*await_ready) () noexcept = ready;
  void (*await_suspend) (std::coroutine_handle<>) noexcept = suspend;
  void (*await_resume) () noexcept = resume;
};

struct task;
struct promise {
  static task gro ();
  static std::suspend_never is () { return {}; }
  static final_aw fs () noexcept { return {}; }
  static void ueh () { __builtin_abort (); }
  task (*get_return_object) () = gro;
  std::suspend_never (*initial_suspend) () = is;
  final_aw (*final_suspend) () noexcept = fs;
  void (*return_value) (int) = store;
  struct Y {
    std::suspend_never operator() (int v) const { yielded += v; return {}; }
  } yield_value;
  struct T {
    template <typename A> A operator() (A a) const
    {
      ++transformed;
      return a;
    }
  } await_transform;
  void (*unhandled_exception) () = ueh;
};
struct task { using promise_type = promise; };
task promise::gro () { return {}; }

task
foo ()
{
  co_yield 5;
  int r = co_await aw {};
  if (r != resume_calls)
    __builtin_abort ();
  co_return 42;
}

template <typename T>
task
bar (T t)
{
  co_yield t;
  T r = co_await aw {};
  if (r != resume_calls)
    __builtin_abort ();
  co_return t;
}

int
main ()
{
  foo ();
  if (got != 42 || yielded != 5 || transformed != 1 || ready_calls != 1
      || susp_calls != 1 || resume_calls != 1 || final_calls != 2)
    __builtin_abort ();
  bar (3);
  if (got != 45 || yielded != 8 || transformed != 2 || ready_calls != 2
      || susp_calls != 2 || resume_calls != 2 || final_calls != 4)
    __builtin_abort ();
}
