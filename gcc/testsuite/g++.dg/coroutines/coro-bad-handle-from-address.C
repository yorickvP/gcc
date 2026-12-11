// { dg-do compile }
// A coroutine_handle whose from_address has the wrong return type is
// diagnosed once, and does not make us crash at later suspension points.

namespace std {
template <typename R, typename...>
struct coroutine_traits {
  using promise_type = typename R::promise_type;
};

template <typename P = void>
struct coroutine_handle;

template <>
struct coroutine_handle<void> {
  static coroutine_handle from_address (void *) noexcept;
  void *address () const noexcept;
  void resume () const noexcept;
  void destroy () const noexcept;
};

template <typename P>
struct coroutine_handle : coroutine_handle<> {};

struct suspend_always {
  bool await_ready () const noexcept;
  void await_suspend (coroutine_handle<>) const noexcept;
  void await_resume () const noexcept;
};
} // namespace std

struct Task {
  struct promise_type {
    std::suspend_always initial_suspend () noexcept;
    std::suspend_always final_suspend () noexcept;
    Task get_return_object () noexcept;
    void unhandled_exception () noexcept;
    void return_value (int) noexcept;
    std::suspend_always yield_value (int) noexcept;
  };
};

Task
foo ()
{
  co_await std::suspend_always (); // { dg-error "must return" }
  co_await std::suspend_always ();
  co_yield 1;
  co_return 2;
}

Task
bar ()
{
  co_yield 1; // { dg-error "must return" }
  co_await std::suspend_always ();
}
