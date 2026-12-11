// PR c++/125313
// { dg-do compile }
// A coroutine_traits template that cannot be instantiated must not ICE.

namespace std {
template <class P = void> struct coroutine_handle;

template <> struct coroutine_handle<void> {
  void *address () const;
};

template <class ::E, class... Args> struct coroutine_traits {}; // { dg-error "does not name a type" }
} // namespace std

struct S {
} s;

void foo () { co_await s; } // { dg-error "cannot instantiate" }
// { dg-error "mismatch" "" { target *-*-* } .-1 }
void bar () { co_yield 1; } // { dg-error "cannot instantiate" }
// { dg-error "mismatch" "" { target *-*-* } .-1 }
void baz () { co_return; } // { dg-error "cannot instantiate" }
// { dg-error "mismatch" "" { target *-*-* } .-1 }

template <typename T>
void qux (T t) { co_await t; co_yield t; co_return; } // { dg-error "cannot instantiate" }
// { dg-error "mismatch" "" { target *-*-* } .-1 }

template void qux (S);
// { dg-prune-output "note:" }
