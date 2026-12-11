// { dg-do run }
// PR102217: co_await of a class temporary selected by ?: used to destroy the
// temporary twice (and ICE'd in flatten_await_stmt with checking).  Self-checking:
// tracks live objects and aborts on a double destroy / leak.
#include <coroutine>
#include <cstdio>
#include <cstdlib>

static int live = 0, ctor = 0, dtor = 0;
struct obj {
  bool valid;
  int v;
  explicit obj(int x) : valid(true), v(x) { ++live; ++ctor; }
  obj(obj &&o) : valid(o.valid), v(o.v) { if (!o.valid) std::abort(); ++live; ++ctor; }
  ~obj() { if (!valid) { std::puts("double destroy!"); std::abort(); } valid = false; --live; ++dtor; }
  bool await_ready() { return false; }
  bool await_suspend(std::coroutine_handle<>) { return false; }
  int await_resume() { return v; }
};

struct task {
  struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { std::abort(); }
  };
};

static int r = 0;
task f(bool a) { r += co_await (a ? obj(1) : obj(2)); }

// Reduced ICE testcase from comment 13 (co_yield with ?: operand).
struct gen {
  struct promise_type {
    gen get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { std::abort(); }
    template <class T> std::suspend_never yield_value(T &&) { return {}; }
  };
};
gen g(bool h) { co_yield h ? nullptr : ""; }

int main() {
  f(true);
  f(false);
  g(true);
  std::printf("r=%d ctor=%d dtor=%d live=%d\n", r, ctor, dtor, live);
  return (r == 3 && live == 0) ? 0 : 1;
}
