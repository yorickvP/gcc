// { dg-do compile }
// { dg-additional-options "-O2 -g -fcompare-debug -Wno-pedantic" }
// The coroutine transformation of a full expression that contains an await
// expression must not depend on the debug statements in a
// statement-expression without an await expression in it (with only one
// statement, its body is that statement alone, unless -g adds a debug
// statement to it).

#include <coroutine>

struct Aw {
  bool await_ready ();
  void await_suspend (std::coroutine_handle<>);
  int await_resume ();
};
struct Obj { int v; Obj (int); ~Obj (); };
struct task {
  struct promise_type {
    task get_return_object ();
    std::suspend_never initial_suspend ();
    std::suspend_never final_suspend () noexcept;
    void return_void ();
    void unhandled_exception ();
  };
};
int use2 (int, int);
int g, gx;

task t1 () { g = use2 (({ Obj (1).v; }), co_await Aw{}); }
task t2 () { g = ({ Obj (1).v; }) + co_await Aw{}; }
task t3 () { if (({ Obj (1).v; }) + co_await Aw{}) g = 1; }
task t4 () { g = ({ Obj (1).v; }) + (gx ? co_await Aw{} : ({ Obj (4).v; })); }
task t5 () { Obj o (({ Obj (1).v; }) + co_await Aw{}); g = o.v; }
task t6 () { g = ({ ({ Obj (1).v; }) + co_await Aw{}; }); }
task t7 () { switch (({ Obj (1).v; }) + co_await Aw{}) { case 3: g = 1; } }
task t8 () { while (({ Obj (1).v; }) > co_await Aw{}) g++; }
task t9 () { g = gx ? ({ Obj (8).v; }) : ({ co_await Aw{}; }); }
task t10 () { g = gx ? ({ Obj (8).v; }) : co_await Aw{}; }
