// PR c++/110171
// { dg-do compile }
// Discarding the result of a co_await whose await_resume returns a class
// type should warn, like discarding the result of await_resume would.

#include <coroutine>

struct task
{
  struct promise_type
  {
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

struct S { int x; ~S (); };
struct T { int x; };
struct [[nodiscard]] N { int x; };
struct [[nodiscard ("msg")]] M { int x; };

template <typename R>
struct aw
{
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) {}
  [[nodiscard]] R await_resume ();
};

template <typename R>
struct aw_plain
{
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) {}
  R await_resume ();
};

struct aw_wur
{
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<>) {}
  __attribute__ ((warn_unused_result)) T await_resume ();
};

task
f ()
{
  co_await aw<S> {};		// { dg-warning "ignoring return value" }
  co_await aw<T> {};		// { dg-warning "ignoring return value" }
  co_await aw_plain<N> {};	// { dg-warning "ignoring returned value of type" }
  co_await aw_plain<M> {};	// { dg-warning "ignoring returned value of type 'M', declared with attribute 'nodiscard': 'msg'" }
  co_await aw_wur {};		// { dg-warning "ignoring return value" }

  co_await aw_plain<S> {};
  co_await aw_plain<T> {};
  (void) co_await aw<S> {};
  (void) co_await aw_plain<N> {};
  S s = co_await aw<S> {};
  int i = (co_await aw_plain<N> {}).x;
}

template <typename U>
task
g ()
{
  co_await aw<U> {};		// { dg-warning "ignoring return value" }
  co_await aw_plain<N> {};	// { dg-warning "ignoring returned value of type" }
  (void) co_await aw<U> {};
}

template task g<S> ();
