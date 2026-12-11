// { dg-do run }
// { dg-additional-options "-DCASE=3" }
// PR97452 reduced (attachment 59162 + comment 15): the await_ready/await_resume of two
// co_awaits in one full-expression must not be interleaved.
// CASE 1: a + b (unsequenced operands), CASE 2: f(a, b) (indeterminately sequenced),
// CASE 3: a << b (sequenced).
#include <coroutine>
#include <cstdio>
#include <cstdlib>
#ifndef CASE
#define CASE 2
#endif
struct task {
  struct promise_type {
    task get_return_object() noexcept { return {}; }
    static std::suspend_never initial_suspend() noexcept { return {}; }
    static std::suspend_never final_suspend() noexcept { return {}; }
    static void return_void() noexcept {}
    static void unhandled_exception() noexcept {}
  };
};
struct Z {
  int a = 0;
  bool await_ready() noexcept {
    std::puts("await_ready");
    if (a != 0) { std::puts("FAIL: await_ready before previous await_resume"); std::abort(); }
    a++;
    return true;
  }
  static void await_suspend(std::coroutine_handle<>) noexcept {}
  int await_resume() noexcept {
    std::puts("await_resume");
    if (a != 1) std::abort();
    a = 0;
    return 0;
  }
} z{};
int add(int a, int b) { return a + b; }
task example() {
#if CASE == 1
  int b = co_await z + co_await z;
#elif CASE == 2
  int b = add(co_await z, co_await z);
#else
  int b = co_await z << co_await z;
#endif
  (void)b;
}
int main() { (void)example(); std::puts("OK"); }
