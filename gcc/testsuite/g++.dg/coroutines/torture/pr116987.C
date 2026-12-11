// PR c++/116987
// { dg-do run }
// final_suspend () may return a reference to an awaiter, here the promise
// itself.

#include <coroutine>

struct task {
  struct promise_type {
    int done = 0;
    task get_return_object () {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () noexcept { return {}; }
    promise_type &final_suspend () noexcept { return *this; }
    bool await_ready () noexcept { return false; }
    void await_suspend (std::coroutine_handle<promise_type> h) noexcept
    {
      if (&h.promise () != this)
	__builtin_abort ();
      done++;
    }
    void await_resume () noexcept {}
    void return_void () {}
    void unhandled_exception () { __builtin_abort (); }
  };
  std::coroutine_handle<promise_type> h;
};

struct awaiter {
  bool suspended = false;
  bool await_ready () noexcept { return false; }
  void await_suspend (std::coroutine_handle<>) noexcept { suspended = true; }
  void await_resume () noexcept {}
};

awaiter fin;

struct task2 {
  struct promise_type {
    task2 get_return_object () {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () noexcept { return {}; }
    awaiter &&final_suspend () noexcept { return static_cast<awaiter &&> (fin); }
    void return_void () {}
    void unhandled_exception () { __builtin_abort (); }
  };
  std::coroutine_handle<promise_type> h;
};

task
f ()
{
  co_return;
}

task2
g ()
{
  co_return;
}

int
main ()
{
  task t = f ();
  if (!t.h.done () || t.h.promise ().done != 1)
    __builtin_abort ();
  t.h.destroy ();

  task2 t2 = g ();
  if (!t2.h.done () || !fin.suspended)
    __builtin_abort ();
  t2.h.destroy ();
}
