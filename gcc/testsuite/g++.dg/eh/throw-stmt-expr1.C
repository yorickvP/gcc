// { dg-do compile }
// { dg-options "-O2" }
// A jump out of the operand of a throw-expression, past a temporary whose
// cleanup must not throw, used to ICE in estimate_num_insns.

struct T { T (int); ~T (); };
struct X { X (int, const T &); };
int g (int);

int
f (int q)
{
  for (int i = 0; i < 10; i++)
    try
      {
	throw X (({ if (q == 1) break;
		    if (q == 2) continue;
		    if (q == 3) return 4;
		    g (q); }), T (20));
      }
    catch (X &)
      {
	g (7);
      }
  return 0;
}
