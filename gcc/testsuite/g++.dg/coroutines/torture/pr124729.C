// { dg-do run }
// Self-checking: records the event trace and compares it to the sequenced order
// required by [dcl.init.list]/4 (each initializer-clause is sequenced before the next).
#include <coroutine>
#include <cstdio>
#include <cstring>

static char trace[256];
static void ev(const char *s) { std::strcat(trace, s); std::strcat(trace, " "); }

struct Tag {
  struct promise_type {
    Tag get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
  };
};

struct S {
  S() { ev("S"); }
  ~S() { ev("~S"); }
};

struct Awaiter {
  bool await_ready() { ev("ready"); return false; }
  bool await_suspend(std::coroutine_handle<>) { ev("suspend"); return false; }
  S await_resume() { ev("resume"); return S{}; }
};

S make() { ev("make"); return S{}; }

Tag Coroutine() {
  S arr[] = {co_await Awaiter{},
             make(),
             co_await Awaiter{}};
}

int main() {
  Coroutine();
  const char *expected =
    "ready suspend resume S make S ready suspend resume S ~S ~S ~S ";
  std::printf("got:      %s\nexpected: %s\n", trace, expected);
  return std::strcmp(trace, expected) != 0;
}
