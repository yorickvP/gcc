// { dg-do run }
// PR97452: await_resume() of the first co_await must run before await_ready() of the second.
#include <coroutine>
#include <exception>
#include <utility>
#include <cstdio>
#include <cstdlib>

struct task {
  struct promise_type {
    task get_return_object() noexcept {
      return task{std::coroutine_handle<promise_type>::from_promise(*this)};
    }
    std::suspend_always initial_suspend() noexcept { return {}; }
    struct yield_awaiter {
      bool await_ready() noexcept { return false; }
      std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h) noexcept {
        auto c = std::exchange(h.promise().continuation, {});
        if (!c) return std::noop_coroutine();
        return c;
      }
      void await_resume() noexcept {}
    };
    yield_awaiter yield_value(int x) noexcept { value = x; return {}; }
    void return_value(int x) noexcept { value = x; }
    yield_awaiter final_suspend() noexcept { return {}; }
    [[noreturn]] void unhandled_exception() noexcept { std::terminate(); }
    int value;
    std::coroutine_handle<> continuation;
  };
  explicit task(std::coroutine_handle<promise_type> coro) noexcept : coro(coro) {}
  task(task&& t) noexcept : coro(std::exchange(t.coro, {})) {}
  ~task() { if (coro) coro.destroy(); }
  bool await_ready() { return false; }
  auto await_suspend(std::coroutine_handle<> h) noexcept {
    coro.promise().continuation = h;
    return coro;
  }
  int await_resume() { return coro.promise().value; }
  std::coroutine_handle<promise_type> coro;
};

task two_values() {
  co_yield 1;
  co_return 2;
}

int result = -1;
task example() {
  task t = two_values();
  result = co_await t + co_await t;
  co_return result;
}

int main() {
  task t = example();
  t.coro.resume();
  std::fprintf(stderr, "result = %d (expected 3)\n", result);
  if (!t.coro.done() || result != 3) std::abort();
}
