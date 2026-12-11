// PR c++/95457
// { dg-do compile }
// If the promise type cannot be found, say which coroutine_traits
// specialization was looked at.

#include <coroutine>
#include <type_traits>

struct dummy_coroutine {};

template <typename T>
concept rvalue_reference = std::is_rvalue_reference_v<T>;

template <typename... Args>
  requires (... && !rvalue_reference<Args>)
struct std::coroutine_traits<dummy_coroutine, Args...>
{
  struct promise_type
  {
    void return_value (int) {}
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    dummy_coroutine get_return_object () { return {}; }
    void unhandled_exception () {}
  };
};

dummy_coroutine
foo (int &&x)
{
  co_return x; // { dg-error "unable to find the promise type for this coroutine" }
  // { dg-message "coroutine_traits<dummy_coroutine, int&&>' has no member named 'promise_type'" "" { target *-*-* } .-1 }
}

dummy_coroutine
bar (int x)
{
  co_return x;
}
