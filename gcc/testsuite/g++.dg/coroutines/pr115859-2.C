// PR c++/115859
// { dg-do compile { target i?86-*-* x86_64-*-* } }
// { dg-additional-options "-O2 -mno-avx2" }
// The actor and destroy functions must be compiled for the target of the
// coroutine, so that the coroutine body can use AVX2 intrinsics.

#include <coroutine>
#include <immintrin.h>

struct task {
  struct promise_type {
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

__m256i a, b, c;

__attribute__((target ("avx2"))) task
f ()
{
  co_await std::suspend_never {};
  c = _mm256_add_epi32 (a, b);
}
