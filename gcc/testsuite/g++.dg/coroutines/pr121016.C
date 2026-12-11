// PR c++/121016
// { dg-additional-options "-Wno-pedantic" }
// co_yield of a variable declared in a statement-expression.
#include <coroutine>
struct gen {
  struct promise_type {
    gen get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    std::suspend_always yield_value(int) { return {}; }
    void return_void() {}
    void unhandled_exception() {}
  };
};
gen f() {
  ({ int r = 0; co_yield r; });
}
gen g (int c) {
  int x = ({ int r = 1; co_yield r; r; });
  ({ int r = x; if (r == c) co_yield r; });
  do { if (c) ({ int r = c; co_yield r; }); } while (0);
}
