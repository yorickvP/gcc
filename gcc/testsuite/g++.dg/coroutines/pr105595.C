// PR c++/105595
// { dg-do compile }
// Locals of a coroutine with a type that has no linkage, or uses the
// anonymous namespace, must not cause -Wsubobject-linkage warnings about
// the compiler-generated frame type, even if the coroutine is defined in a
// header.

#include <coroutine>

struct task
{
  struct promise_type
  {
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

namespace { struct anon_ns_t {}; }

#line 25 "pr105595.h"
task
foo ()
{
  anon_ns_t anon_ns;
  struct inner_class_t {} inner_class;
  auto a_lambda = [] {};
  co_await std::suspend_never {};
} // { dg-bogus "has a field" }

template <typename T>
task
bar (T)
{
  anon_ns_t anon_ns;
  struct inner_class_t {} inner_class;
  auto a_lambda = [] {};
  co_await std::suspend_never {};
} // { dg-bogus "has a field" }

template task bar (int);

// The warning is still given for user-written classes.
struct S { anon_ns_t a; }; // { dg-warning "uses the anonymous namespace" }
