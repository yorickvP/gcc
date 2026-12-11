// { dg-do run }
// { dg-additional-options "-std=c++20" }
// PR124730: coroutine destroyed while suspended in the middle of an aggregate initialization
#include <coroutine>
#include <cstdio>

static int live;
struct S {
  S() { ++live; std::puts(" S"); }
  S(const S &) { ++live; std::puts(" S(copy)"); }
  ~S() { --live; std::puts("~S"); }
};

struct Tag : std::coroutine_handle<> {
  struct promise_type {
    Tag get_return_object() { return {std::coroutine_handle<promise_type>::from_promise(*this)}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
  };
};

struct Awaiter {
  bool suspend;
  bool await_ready() { std::puts("ready"); return false; }
  bool await_suspend(std::coroutine_handle<>) { std::puts("suspend"); return suspend; }
  S await_resume() { std::puts("resume"); return S{}; }
};

struct A { S s1; S s2; };

Tag Coroutine() {
  A s = {.s1 = co_await Awaiter{false},
         .s2 = co_await Awaiter{true}};
}

int main() {
  Coroutine().destroy();
  std::printf("live=%d\n", live);
  return live != 0;
}
