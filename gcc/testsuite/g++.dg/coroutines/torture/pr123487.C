// { dg-do run }
// PR123487: ICE in verify_gimple_stmt for "tmp_with_dtor() == x && co_await aw"
// (a class temporary with a non-trivial destructor in the LHS of && whose RHS
// contains co_await).
#include <coroutine>
#include <cstdio>
#include <cstdlib>

static int live = 0, resumed = 0;
struct c {
  int v;
  c(int x) : v(x) { ++live; }
  c(const c &o) : v(o.v) { ++live; }
  ~c() { --live; }
  friend bool operator==(c a, c b) { return a.v == b.v; }
};
c make(int x) { return c(x); }

struct task {
  struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { std::abort(); }
  };
};
struct aw {
  bool await_ready() { return false; }
  bool await_suspend(std::coroutine_handle<>) { return false; }
  int await_resume() { ++resumed; return 1; }
};

c k(1);
task asyncfunc(int n) {
  make(n) == k && co_await aw{};
}

int main() {
  asyncfunc(1);   // == true  -> co_await evaluated
  asyncfunc(2);   // == false -> co_await skipped
  std::printf("resumed=%d (expect 1) live=%d (expect 1)\n", resumed, live);
  return (resumed == 1 && live == 1) ? 0 : 1;
}
