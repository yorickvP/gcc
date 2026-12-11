// { dg-do run }
// PR124738: ICE (checking) when the operand of co_await is a conditional
// expression yielding a class prvalue awaiter.
#include <coroutine>

struct Tag {
  struct promise_type {
    Tag get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
  };
};

Tag Coroutine() {
  co_await (true ? std::suspend_never{} : std::suspend_never{});
}

int main() {
  Coroutine();
}
