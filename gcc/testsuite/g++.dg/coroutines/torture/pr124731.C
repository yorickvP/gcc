// { dg-do run }
// { dg-additional-options "-std=c++20" }
// PR124731: awaiter temporaries in aggregate initialization are destroyed at the
// end of each initializer-clause instead of at the end of the full-expression.
#include <coroutine>
#include <cstdio>
#include <cstring>

struct Tag {
  struct promise_type {
    Tag get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
  };
};

static char log_[64];
static void note(char c) { size_t n = std::strlen(log_); log_[n] = c; log_[n + 1] = 0; }

struct Awaiter {
  bool await_ready() { return true; }
  bool await_suspend(std::coroutine_handle<>) { return false; }
  int await_resume() { note('r'); return 0; }
  ~Awaiter() { note('~'); }
};

struct A { int a; int b; };

Tag check() {   // non-coroutine semantics reference (same function is a coroutine, but no co_await involved in a1)
  A a1 = {.a = Awaiter{}.await_resume(), .b = Awaiter{}.await_resume()};
  (void)a1;
  co_return;
}
Tag coro() {
  A a2 = {.a = co_await Awaiter{}, .b = co_await Awaiter{}};
  (void)a2;
}
Tag coro_paren() {          // C++20 parenthesized aggregate init
  A a3 (co_await Awaiter{}, co_await Awaiter{});
  (void)a3;
}
struct B { int a; int b; B(int x, int y) : a(x), b(y) {} };
Tag coro_ctor() {           // constructor call: for comparison
  B b (co_await Awaiter{}, co_await Awaiter{});
  (void)b;
}

int main() {
  int fails = 0;
  const char *names[] = {"plain", "co_await braced", "co_await paren-agg", "co_await ctor"};
  Tag (*fns[])() = {check, coro, coro_paren, coro_ctor};
  for (int i = 0; i < 4; ++i) {
    log_[0] = 0;
    fns[i]();
    bool ok = std::strcmp(log_, "rr~~") == 0;
    std::printf("%-20s %s %s\n", names[i], log_, ok ? "ok" : "FAIL (expected rr~~)");
    fails += !ok;
  }
  return fails;
}
