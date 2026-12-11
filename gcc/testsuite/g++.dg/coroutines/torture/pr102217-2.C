// { dg-do run }
// PR102217 variant: temporaries in both arms of ?: inside a co_await operand.
// Trunk (checking) ICEs at flatten_await_stmt; release GCC 16.2 evaluates BOTH arms (tmps=4, expected 2).
#include <coroutine>
#include <cstdio>
#include <cstdlib>
static int tmps = 0;
struct tmp { int v; tmp(int x):v(x){ ++tmps; std::printf("tmp(%d)\n", x);} ~tmp(){} };
struct obj {
  int v;
  explicit obj(int x) : v(x) {}
  ~obj() {}
  bool await_ready() { return false; }
  bool await_suspend(std::coroutine_handle<>) { return false; }
  int await_resume() { return v; }
};
struct task { struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { std::abort(); } }; };
static int r = 0;
task f(bool a) { r += co_await (a ? obj(tmp(1).v) : obj(tmp(2).v)); }
int main() { f(true); f(false); std::printf("r=%d tmps=%d\n", r, tmps); return (r==3 && tmps==2)?0:1; }
