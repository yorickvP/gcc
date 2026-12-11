// { dg-do run }
// ready/suspend of BOTH arms are evaluated unconditionally, only resume is conditional)
#include <coroutine>
#include <cstdio>
#include <cstring>

static char trace[512];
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

struct S { S() { ev("S"); } ~S() { ev("~S"); } };

template <typename T, char C>
struct Awaiter {
  bool await_ready() { ev(C == 'c' ? "ready_c" : C == 't' ? "ready_t" : "ready_e"); return false; }
  bool await_suspend(std::coroutine_handle<>) { ev(C == 'c' ? "susp_c" : C == 't' ? "susp_t" : "susp_e"); return false; }
  T await_resume() { ev(C == 'c' ? "res_c" : C == 't' ? "res_t" : "res_e"); return T{true}; }
};
template <char C> struct Awaiter<S, C> {
  bool await_ready() { ev(C == 't' ? "ready_t" : "ready_e"); return false; }
  bool await_suspend(std::coroutine_handle<>) { ev(C == 't' ? "susp_t" : "susp_e"); return false; }
  S await_resume() { ev(C == 't' ? "res_t" : "res_e"); return S{}; }
};

Tag Coroutine() {
  S s[] = {co_await Awaiter<bool, 'c'>{} ? co_await Awaiter<S, 't'>{}
                                         : co_await Awaiter<S, 'e'>{}};
}

int main() {
  Coroutine();
  const char *expected = "ready_c susp_c res_c ready_t susp_t res_t S ~S ";
  std::printf("got:      %s\nexpected: %s\n", trace, expected);
  return std::strcmp(trace, expected) != 0;
}
