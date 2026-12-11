// { dg-do run }
// { dg-additional-options "-DVARIANT=2" }
// PR121978: co_return (b ? co_await g(S{}) : 2); with return_value(int&&)
#include <coroutine>
#include <cstdio>
#include <cstdlib>

static int s_ctors, g_calls;

struct task {
  struct promise_type;
  using handle_type = std::coroutine_handle<promise_type>;
  struct promise_type {
    auto initial_suspend() noexcept { return std::suspend_always{}; }
    auto final_suspend() noexcept { return std::suspend_always{}; }
#if VARIANT == 2
    void return_value(int v) noexcept { value = v; }
#else
    void return_value(int&& v) noexcept { value = v; }
#endif
    task get_return_object() noexcept { return task{handle_type::from_promise(*this)}; }
    void unhandled_exception() noexcept {}
    int value{};
  };
  task(handle_type h) : h{h} {}
  ~task() { if (h) h.destroy(); }
  bool await_ready() const noexcept { return false; }
  bool await_suspend(std::coroutine_handle<>) noexcept { h.resume(); return false; }
  int await_resume() noexcept { return h.promise().value; }
  void resume() { if (!h.done()) h.resume(); }
  handle_type h;
};

struct S {
  S() { ++s_ctors; }
  S(const S&) { ++s_ctors; }
  S(S&&) { ++s_ctors; }
  ~S() {}
};

task g(S) { ++g_calls; co_return 1; }

#if VARIANT == 1
template <class T> T identity(T x) { return x; }
task f(bool b) {
  auto out = identity(b ? co_await g(S{}) : 2);
  co_return out;
}
#else
task f(bool b) {
  co_return (b ? co_await g(S{}) : 2);
}
#endif

int main() {
  int bad = 0;
  {
    task t = f(false);
    t.resume();
    std::printf("f(false): value=%d s_ctors=%d g_calls=%d (expect 2 0 0)\n", t.h.promise().value, s_ctors, g_calls);
    bad |= t.h.promise().value != 2 || s_ctors != 0 || g_calls != 0;
  }
  s_ctors = g_calls = 0;
  {
    task t = f(true);
    t.resume();
    std::printf("f(true):  value=%d g_calls=%d (expect 1 1)\n", t.h.promise().value, g_calls);
    bad |= t.h.promise().value != 1 || g_calls != 1;
  }
  return bad;
}
