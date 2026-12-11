// PR c++/127993
// { dg-do compile }
// The alignment and direction arguments of __builtin_coro_promise must be
// integer constants; a (link-time) constant address is not enough.

int x;
constexpr __SIZE_TYPE__ al = 16;

void *f1 (void *h) { return __builtin_coro_promise (h, (__SIZE_TYPE__) &x, true); } // { dg-error "align argument to '__builtin_coro_promise' must be an integer constant" }
void *f2 (void *h) { return __builtin_coro_promise (h, 8, (int) (__INTPTR_TYPE__) &x); } // { dg-error "direction argument to '__builtin_coro_promise' must be an integer constant" }
void *f3 (void *h, __SIZE_TYPE__ a) { return __builtin_coro_promise (h, a, true); } // { dg-error "align argument" }
void *f4 (void *h, bool b) { return __builtin_coro_promise (h, 8, b); } // { dg-error "direction argument" }

void *ok1 (void *h) { return __builtin_coro_promise (h, al, false); }
template <typename T>
void *ok2 (void *h) { return __builtin_coro_promise (h, alignof (T), sizeof (T) > 1); }
void *i1 = ok2<double> (0);

template <__SIZE_TYPE__ N>
void *bad1 (void *h) { return __builtin_coro_promise (h, N + (__SIZE_TYPE__) &x, true); } // { dg-error "align argument" }
void *i2 = bad1<1> (0);

template <typename T>
void *bad2 (void *h, T t) { return __builtin_coro_promise (h, 8, t); } // { dg-error "direction argument" }
void *i3 = bad2<bool> (0, true);
