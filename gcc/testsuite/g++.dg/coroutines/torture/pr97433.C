// { dg-do run }
// PR97433: await_resume of the first co_await in an expression is evaluated
// only after the second co_await has already suspended.
#include <coroutine>
#include <cstdio>
#include <cstdlib>

static int counter = 0;

struct task {
  struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { std::abort(); }
  };
};

// Each await "produces" the next value: suspend bumps the counter, resume reads it.
struct next_value {
  bool await_ready() { return false; }
  bool await_suspend(std::coroutine_handle<>) { ++counter; return false; }
  int await_resume() { return counter; }
};

static int result = -1;
task t() { result = co_await next_value{} + co_await next_value{}; }

int main() {
  t();
  std::printf("result = %d (expected 3)\n", result);
  return result == 3 ? 0 : 1;
}
