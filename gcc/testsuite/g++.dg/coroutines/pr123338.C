// PR c++/123338
// { dg-additional-options "-fsyntax-only" }
// A promise type that is not a class type must be diagnosed, not ICE.

#include <coroutine>

template<>
struct std::coroutine_traits<int, int> {
  using promise_type = int;
};

int
coro (int x)
{
  co_return 42; // { dg-error "the promise type '\[^'\]*' .aka 'int'. for this coroutine is not a class type" }
}

struct E { enum class promise_type { a }; };

E
coro2 ()
{
  co_await std::suspend_never {}; // { dg-error "is not a class type" }
  co_yield 1;
  co_return;
}
