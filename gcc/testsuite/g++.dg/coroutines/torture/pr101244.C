// { dg-do run }
// PR101244: co_await in the unselected arm of ?: is evaluated anyway.
#include <coroutine>
#include <cstdio>
#include <cstdlib>

static int s_ctor = 0, g_ran = 0;

struct task {
  struct promise_type;
  using handle_type = std::coroutine_handle<promise_type>;
  struct promise_type {
    auto initial_suspend() noexcept { return std::suspend_always{}; }
    auto final_suspend() noexcept { return std::suspend_always{}; }
    void return_value(int v) noexcept { value = v; }
    task get_return_object() noexcept { return task{handle_type::from_promise(*this)}; }
    void unhandled_exception() noexcept {}
    int value{};
  };
  task(handle_type h) : h{h} {}
  task(task &&o) : h(o.h) { o.h = {}; }
  ~task() { if (h) h.destroy(); }
  bool await_ready() const noexcept { return false; }
  bool await_suspend(std::coroutine_handle<>) noexcept { h.resume(); return true; }
  int await_resume() noexcept { return h.promise().value; }
  void resume() { if (!h.done()) h.resume(); }
  handle_type h;
};

struct S {
  S() { ++s_ctor; }
  S(const S &) { ++s_ctor; }
  S(S &&) { ++s_ctor; }
  ~S() {}
};

task g(S) { ++g_ran; co_return 1; }

task f(bool b) {
#ifdef SPLIT
  auto x = b ? co_await g(S{}) : 2;
  co_return x;
#else
  co_return b ? co_await g(S{}) : 2;
#endif
}

int main() {
  task t = f(false);
  t.resume();
  int v = t.h.promise().value;
  std::printf("value=%d S-ctors=%d g-ran=%d done=%d\n", v, s_ctor, g_ran, (int)t.h.done());
  if (v != 2 || s_ctor != 0 || g_ran != 0 || !t.h.done())
    { std::puts("FAIL"); return 1; }
  std::puts("OK");
}
