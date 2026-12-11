// { dg-do compile }
// Discarding the result of a co_yield whose await_resume is [[nodiscard]]
// (or returns a [[nodiscard]] type) warns, like discarding a co_await.

#include <coroutine>

struct S { int i; ~S (); };
struct [[nodiscard]] ND { int i; };

template <typename R>
struct aw {
  bool await_ready () noexcept { return true; }
  void await_suspend (std::coroutine_handle<>) noexcept {}
  [[nodiscard]] R await_resume () noexcept;
};

struct aw_nd {
  bool await_ready () noexcept { return true; }
  void await_suspend (std::coroutine_handle<>) noexcept {}
  ND await_resume () noexcept;
};

struct task {
  struct promise_type {
    task get_return_object () noexcept { return {}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void unhandled_exception () {}
    void return_void () {}
    aw<int> yield_value (int);
    aw<S> yield_value (long);
    aw_nd yield_value (char);
    std::suspend_never yield_value (double);
  };
};

task
f ()
{
  co_yield 1;		// { dg-warning "ignoring return value" }
  co_yield 1L;		// { dg-warning "ignoring return value" }
  co_yield 'a';		// { dg-warning "ignoring returned value" }
  co_yield 1.0;
  (void) (co_yield 1);
  (void) (co_yield 1L);
  (void) (co_yield 'a');
  int i = co_yield 1;
  S s = co_yield 1L;
}

template <typename T>
task
g (T t)
{
  co_yield t;		// { dg-warning "ignoring return value" }
  (void) (co_yield t);
}

template task g (int);
