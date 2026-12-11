// Common code for the flatten-fuzz-*.C tests (which were found by comparing
// randomly generated coroutines with another implementation): objects and
// awaiters that log what happens to them, and a driver.
#include <coroutine>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <utility>

static int g_oid = 0;
static const void *g_alive[8192];
static int g_slot[1024];

static char g_log[1 << 16];
static unsigned g_log_len;

__attribute__((noinline)) static void lg(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  g_log_len += vsnprintf(g_log + g_log_len, sizeof g_log - g_log_len - 2, fmt, ap);
  va_end(ap);
  g_log[g_log_len++] = '\n';
  g_log[g_log_len] = 0;
}

// Compare the log with what we expect.
static int check(const char *expected) {
  if (__builtin_strcmp(g_log, expected) == 0)
    return 0;
  fprintf(stderr, "got:\n%sexpected:\n%s", g_log, expected);
  abort();
}

__attribute__((noinline)) static int newobj(const void *p) {
  int id = ++g_oid;
  if (id >= 8192) { lg("TOO-MANY-OBJECTS"); exit(3); }
  g_alive[id] = p;
  return id;
}
__attribute__((noinline)) static void delobj(const void *p, int id, const char *k) {
  if (id <= 0 || id >= 8192 || g_alive[id] != p)
    lg("BAD-DTOR %s#%d", k, id);
  else
    g_alive[id] = nullptr;
}
__attribute__((noinline)) static void chkobj(const void *p, int id, const char *k) {
  if (id <= 0 || id >= 8192 || g_alive[id] != p)
    lg("USE-DEAD %s#%d", k, id);
}

struct Ex { int id; };

struct T {
  int v, oid;
  explicit T(int v) : v(v), oid(newobj(this)) { lg("ctor T#%d v=%d", oid, v); }
  T(const T &o) : v(o.v), oid(newobj(this)) {
    chkobj(&o, o.oid, "T");
    lg("copy T#%d<-#%d v=%d", oid, o.oid, v);
  }
  T(T &&o) : v(o.v), oid(newobj(this)) {
    chkobj(&o, o.oid, "T");
    lg("move T#%d<-#%d v=%d", oid, o.oid, v);
  }
  T &operator=(const T &) = delete;
  ~T() { delobj(this, oid, "T"); lg("dtor T#%d v=%d", oid, v); }
  int get() const { chkobj(this, oid, "T"); lg("use T#%d v=%d", oid, v); return v; }
};

__attribute__((noinline)) static void bind(const T &t) { chkobj(&t, t.oid, "T"); lg("bind T#%d", t.oid); }
__attribute__((noinline)) static int tv(const T &t) { return t.get(); }
__attribute__((noinline)) static int tvv(T t) { return t.get() + 1; }
__attribute__((noinline)) static T mkT(int v) { lg("mkT %d", v); return T(v); }
__attribute__((noinline)) static T tadd(const T &t, int v) { lg("tadd %d", v); return T(t.get() + v); }

__attribute__((noinline)) static int f(int id, int a) { lg("f%d %d", id, a); return a + 1; }
__attribute__((noinline)) static int f2(int id, int a, int b) { lg("f%d %d %d", id, a, b); return a - b; }
__attribute__((noinline)) static int ft(int id, int a) { lg("ft%d %d throw", id, a); throw Ex{id}; }
__attribute__((noinline)) static int *slotp(int id, int v) { lg("slot%d %d", id, v); g_slot[id] = v; return &g_slot[id]; }

struct P { int a, b; };
__attribute__((noinline)) static int psum(P p) { lg("psum %d %d", p.a, p.b); return p.a - p.b; }

// Awaiter kinds.
enum { K_RDY, K_VOID, K_FALSE, K_TRUE, K_SYM, K_THR_RDY, K_THR_SUS };
// Result kinds.
enum { R_INT, R_BOOL, R_REF, R_VOID, R_T, R_SET };

template <int K> struct AwBase {
  int id, v, oid;
  int *p = nullptr;
  AwBase(int id, int v) : id(id), v(v), oid(newobj(this)) { lg("ctor A#%d aw%d v=%d", oid, id, v); }
  AwBase(int id, int *p) : id(id), v(*p), oid(newobj(this)), p(p) { lg("ctor A#%d aw%d ref=%d", oid, id, v); }
  AwBase(int id, int *p, int v) : id(id), v(v), oid(newobj(this)), p(p) { lg("ctor A#%d aw%d set=%d", oid, id, v); }
  AwBase(const AwBase &o) : id(o.id), v(o.v), oid(newobj(this)), p(o.p) {
    chkobj(&o, o.oid, "A");
    lg("copy A#%d<-#%d aw%d", oid, o.oid, id);
  }
  AwBase(AwBase &&o) : id(o.id), v(o.v), oid(newobj(this)), p(o.p) {
    chkobj(&o, o.oid, "A");
    lg("move A#%d<-#%d aw%d", oid, o.oid, id);
  }
  ~AwBase() { delobj(this, oid, "A"); lg("dtor A#%d aw%d", oid, id); }
  bool await_ready() {
    chkobj(this, oid, "A");
    bool r = K == K_RDY || K == K_THR_RDY;
    lg("aw%d ready %d", id, (int)r);
    return r;
  }
  auto await_suspend(std::coroutine_handle<> h) {
    chkobj(this, oid, "A");
    lg("aw%d suspend", id);
    if constexpr (K == K_FALSE) return false;
    else if constexpr (K == K_TRUE) return true;
    else if constexpr (K == K_SYM) return h;
    else return;
  }
  void resumed() {
    chkobj(this, oid, "A");
    lg("aw%d resume v=%d", id, v);
    if (K == K_THR_RDY || K == K_THR_SUS) { lg("aw%d throw", id); throw Ex{100 + id}; }
  }
};

template <int K, int R> struct Aw;
template <int K> struct Aw<K, R_INT> : AwBase<K> {
  using AwBase<K>::AwBase;
  int await_resume() { this->resumed(); return this->v; }
};
template <int K> struct Aw<K, R_BOOL> : AwBase<K> {
  using AwBase<K>::AwBase;
  bool await_resume() { this->resumed(); return this->v & 1; }
};
template <int K> struct Aw<K, R_REF> : AwBase<K> {
  using AwBase<K>::AwBase;
  int &await_resume() { this->resumed(); return *this->p; }
};
template <int K> struct Aw<K, R_VOID> : AwBase<K> {
  using AwBase<K>::AwBase;
  void await_resume() { this->resumed(); }
};
template <int K> struct Aw<K, R_T> : AwBase<K> {
  using AwBase<K>::AwBase;
  T await_resume() { this->resumed(); return T(this->v); }
};
template <int K> struct Aw<K, R_SET> : AwBase<K> {
  using AwBase<K>::AwBase;
  int await_resume() { this->resumed(); *this->p = this->v; return this->v; }
};

template <int K, int R> __attribute__((noinline)) Aw<K, R> mkA(int id, int v) {
  lg("mkA%d %d", id, v);
  return Aw<K, R>(id, v);
}

struct Task {
  struct promise_type {
    int result = -1;
    Task get_return_object() { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }
    std::suspend_always initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { lg("final"); return {}; }
    void return_value(int v) { lg("return %d", v); result = v; }
    std::suspend_always yield_value(int v) { lg("yield %d", v); return {}; }
    void unhandled_exception() { lg("unhandled"); }
  };
  std::coroutine_handle<promise_type> h;
};

Task coro(int p);

static int run(int destroy_at) {
  Task t = coro(3);
  int steps = 0;
  while (!t.h.done()) {
    if (steps == destroy_at) {
      lg("main destroy");
      t.h.destroy();
      goto out;
    }
    lg("main resume %d", steps++);
    t.h.resume();
    if (steps > 500) { lg("TOO-MANY-STEPS"); return 1; }
  }
  lg("main done result=%d", t.h.promise().result);
  t.h.destroy();
out:
  for (int i = 1; i <= g_oid && i < 8192; ++i)
    if (g_alive[i]) lg("LEAK #%d", i);
  lg("end");
  return 0;
}

// ---- extensions (v2) ----
template <int K> struct AwTR : AwBase<K> {
  T *tp;
  AwTR(int id, T *tp) : AwBase<K>(id, tp->v), tp(tp) {}
  T &await_resume() { this->resumed(); chkobj(tp, tp->oid, "T"); return *tp; }
};
template <int K, int R> struct Able {
  int id, v;
  Able(int id, int v) : id(id), v(v) { lg("able%d %d", id, v); }
  Aw<K, R> operator co_await() && { lg("able%d op", id); return Aw<K, R>(id, v); }
};
struct BF { int a : 5; int b : 6; };
struct VB {
  virtual int vf(int a) { lg("vf %d", a); return a + 2; }
  virtual ~VB() {}
};
struct VD : VB {
  int vf(int a) override { lg("vdf %d", a); return a + 3; }
};
__attribute__((noinline)) static int tdel(T *t) { int v = t->get(); delete t; return v; }
struct R2 {
  int a[2];
  const int *begin() const { return a; }
  const int *end() const { return a + 2; }
};
__attribute__((noinline)) static R2 mkR(int v) { lg("mkR %d", v); return R2{{v, v + 1}}; }

// ---- extensions (v3) ----
template <int K> struct AwP : AwBase<K> {
  using AwBase<K>::AwBase;
  int *await_resume() { this->resumed(); return this->p; }
};

// ---- extensions (v4) ----
static int gx = 4;
__attribute__((noinline)) static int bumpg(int id, int a) { lg("bump%d %d gx=%d", id, a, gx); gx += a; return gx; }
__attribute__((noinline)) static int *parr(int id, int *a) { lg("parr%d", id); return a; }

// ---- extensions (v5) ----
#include <initializer_list>
__attribute__((noinline)) static int ci(int id, const int &a) { lg("ci%d %d", id, a); return a + 1; }
__attribute__((noinline)) static int &pick(int id, int c, int &a, int &b) { lg("pick%d %d", id, c); return (c & 1) ? a : b; }
__attribute__((noinline)) static int isum(std::initializer_list<int> l) {
  int s = 0;
  for (int v : l) s = s * 3 + v;
  lg("isum %d", s);
  return s;
}

