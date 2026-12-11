// { dg-do compile { target c++20 } }
// PR c++/115731: the closure type of a non-generic coroutine lambda must be
// complete when overload resolution for the promise constructor (which
// gets the closure object as its first argument) is done.
#include <coroutine>
#include <type_traits>

template <typename T>
struct mysizeof { static inline constexpr int value{sizeof(T)}; };

struct coro {
  struct promise_type {
    promise_type() = default;

    template <typename T>
      requires (mysizeof<std::remove_reference_t<T>>::value > 100)
    explicit promise_type(T&&) {}

    coro get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { throw; }
  };
};

int main() {
  struct foo { coro operator()() const { co_return; } };
  foo{}();
  ([]() -> coro { co_return; })();
  ([](auto) -> coro { co_return; })(0);
}
