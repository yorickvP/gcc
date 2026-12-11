// PR c++/121862
// { dg-additional-options "-fsyntax-only -w" }
// A coroutine whose parameter-declaration-clause is just '...'.

#include <coroutine>

struct task {
  struct promise_type {
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

task f (int a, ...) { co_return; } // { dg-error "'co_return' cannot be used in a varargs function" }
task g (...) { co_return; } // { dg-error "'co_return' cannot be used in a varargs function" }
task h (...) { co_yield 1; } // { dg-error "'co_yield' cannot be used in a varargs function" }

template<typename T>
task l (T... vals) // { dg-error "contains no parameter packs" }
{
  int v;
  co_return; // { dg-error "varargs function" }
}

template<typename T>
task m (...) { co_return; } // { dg-error "'co_return' cannot be used in a varargs function" }

auto lam = [] (...) -> task { co_return; }; // { dg-error "'co_return' cannot be used in a varargs function" }
