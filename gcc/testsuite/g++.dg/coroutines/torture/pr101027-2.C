// { dg-do run }
// PR101027 comment 9: co_return a && co_await b;  and fold expressions.
#include <coroutine>
#include <cstdio>
#include <exception>

static int inner_runs;
struct Coro {
  struct promise_type {
    Coro get_return_object() noexcept { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_value(bool) noexcept {}
    void unhandled_exception() noexcept { std::terminate(); }
  };
  bool await_ready() { return false; }
  bool await_suspend(std::coroutine_handle<>) { return false; }
  bool await_resume() { return false; }
};

Coro inner() { ++inner_runs; co_return false; }
Coro test_short_circuit(bool run_inner) { co_return run_inner && co_await inner(); }
template <bool... pack>
Coro test_fold(bool run_inner) { co_return ((pack == run_inner && co_await inner()), ...); }

int main(int argc, char **) {
  bool run_inner = argc > 1;   // false
  int fails = 0;
  test_short_circuit(run_inner);
  if (inner_runs) { std::printf("FAIL: co_return a && co_await: inner ran %d\n", inner_runs); fails++; }
  inner_runs = 0;
  test_fold<true, true, true>(run_inner);
  if (inner_runs) { std::printf("FAIL: fold: inner ran %d\n", inner_runs); fails++; }
  if (!fails) std::puts("ok");
  return fails;
}
