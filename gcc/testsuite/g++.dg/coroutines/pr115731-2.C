// { dg-do compile { target c++20 } }
// PR c++/115731: as pr115731.C, with the constraint from the PR.
#include <coroutine>
#include <concepts>
#include <type_traits>

struct Base {};
struct coro {
  struct promise_type {
    promise_type() = default;
    template <typename T>
      requires std::derived_from<std::remove_cvref_t<T>, Base>
    explicit promise_type(T&&) {}
    coro get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { throw; }
  };
};

int main() {
  ([]() -> coro { co_return; })();
}
