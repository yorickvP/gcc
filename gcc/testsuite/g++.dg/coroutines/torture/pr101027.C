// { dg-do run }
// PR101027: && / || / comma containing co_await not at top of statement do not short-circuit.
#include <coroutine>
#include <cstdlib>
#include <cstdio>

static int awaited;   // number of times await_ready was evaluated

struct task {
  struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void unhandled_exception() { std::abort(); }
    void return_void() {}
  };
};

struct Aw {
  bool await_ready() { ++awaited; return true; }
  void await_suspend(std::coroutine_handle<>) {}
  bool await_resume() { return true; }
};

static int fails;
#define CHECK(name) do { if (awaited) { std::printf("FAIL: %s evaluated co_await %d time(s)\n", name, awaited); ++fails; } awaited = 0; } while (0)

volatile bool f = false;

task t_while() { while (f && co_await Aw{}); co_return; }                   // comment 0
task t_comma() { (0, f && static_cast<const bool&>(!!(co_await Aw{}))); co_return; } // comment 5
task t_dowhile() { do {} while (f && static_cast<const bool&>(!!(co_await Aw{}))); co_return; } // comment 6
task t_return_like() { bool b = (f && co_await Aw{}) || false; (void)b; co_return; }
task t_or() { if ((!f || co_await Aw{}) && true) {} co_return; }
task t_init() { bool b = f && static_cast<const bool&>(!!(co_await Aw{})); (void)b; co_return; } // comment 5 "ignored" case

int main() {
  t_while();      CHECK("while (f && co_await)");
  t_comma();      CHECK("(0, f && ...co_await...)");
  t_dowhile();    CHECK("do..while (f && ...co_await...)");
  t_return_like();CHECK("(f && co_await) || false");
  t_or();         CHECK("(!f || co_await) && true");
  t_init();       CHECK("bool b = f && ...co_await...");
  if (fails) return 1;
  std::puts("ok");
}
