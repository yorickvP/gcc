// { dg-do compile }
// { dg-additional-options "-O2 -g -fcompare-debug -Wno-pedantic" }
// The coroutine transformation of a statement-expression that contains an
// await expression or a co_return statement must not depend on the debug
// statements in it (with only one statement, the front end used to
// represent the body by that statement alone, unless -g added a debug
// statement to it).

#include <coroutine>

struct Aw {
  bool await_ready ();
  void await_suspend (std::coroutine_handle<>);
  int await_resume ();
};
struct Obj { int v; Obj (int); ~Obj (); };
struct ObjAw {
  bool await_ready ();
  void await_suspend (std::coroutine_handle<>);
  Obj await_resume ();
};
struct task {
  struct promise_type {
    task get_return_object ();
    std::suspend_never initial_suspend ();
    std::suspend_never final_suspend () noexcept;
    void return_void ();
    void unhandled_exception ();
  };
};
void g (int);
int n;
bool c;

task t1 () { int q = ({ co_await Aw{}; }); g (q); }
task t2 () { int q = ({ co_await Aw{}; }) + 1; g (q); }
task t3 () { int q = 1 + ({ g (1); co_await Aw{}; }); g (q); }
task t4 () { ({ co_await Aw{}; }); }
task t5 () { int q = ({ co_await Aw{} + Obj (2).v; }) + Obj (3).v; g (q); }
task t6 () { int v = (({ while (n < 3) n += co_await Aw{}; }), co_await Aw{}); g (v); }
task t7 () { int v = (({ switch (n) { case 0: n = co_await Aw{}; } }), co_await Aw{}); g (v); }
task t8 () { int v = (({ if (c) co_return; }), co_await Aw{}); g (v); }
task t9 () { c ? ({ co_return; }) : (void) co_await Aw{}; }
task t10 () { Obj o = ({ co_await ObjAw{}; }); g (o.v); }
task t11 () { if (({ co_await Aw{} + Obj (1).v; })) g (1); }

template <typename T>
task t12 ()
{
  T v = (({ while (n < 3) n += co_await Aw{}; }), (T) co_await Aw{});
  T q = ({ (T) co_await Aw{} + Obj (2).v; }) + Obj (3).v;
  g (v + q);
}
template task t12<int> ();
