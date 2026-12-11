// PR c++/127296
// { dg-do compile { target c++23 } }
// { dg-additional-options "-fcontracts" }
// A coroutine behaves as if its parameters had no top-level cv-qualifiers
// ([dcl.fct.def.coroutine]), so a non-reference parameter that is odr-used
// in a postcondition cannot be const ([dcl.contract.func]).

#include <coroutine>

struct task
{
  struct promise_type
  {
    task get_return_object () { return {}; }
    std::suspend_always initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

task by_value (const int x) post (x > 0) { co_return; } // { dg-error "value parameter 'x' of a coroutine" }

task non_const (int x) post (x > 0) { co_return; } // { dg-error "must be const" }
// { dg-error "value parameter 'x' of a coroutine" "" { target *-*-* } .-1 }

task by_ref (const int &x) post (x > 0) { co_return; }

task in_pre (int x) pre (x > 0) { co_return; }

task unevaluated (const int x) post (sizeof (x) > 0) { co_return; }

int not_a_coroutine (const int x) post (x > 0) { return x; }

// The postcondition is only on a previous declaration.
task decl_first (const int x) post (x > 0);
task decl_first (const int x) { co_return; } // { dg-error "value parameter 'x' of a coroutine" }

template <typename T>
task tmpl (const T x, const T &y) post (x > 0 && y > 0) { co_return; } // { dg-error "value parameter 'x' of a coroutine" }

template task tmpl (const int, const int &);

struct A
{
  task mem (const int x, const int y) post (y > 0) { co_return; } // { dg-error "value parameter 'y' of a coroutine" }
};
