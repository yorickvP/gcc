// A nested requirement that uses a local variable of a template depends on
// the template parameters through the type of the variable; we cached its
// satisfaction for the first instantiation of the template.
// { dg-do compile { target c++20 } }

template<typename T> concept C = T::value;
struct Y { static constexpr bool value = true; };
struct N { static constexpr bool value = false; };
struct W { Y y; N n; };

template<typename T>
void
f1 (T w)
{
  T e = w;
  static_assert (C<T> == requires { requires C<decltype (e)>; });
  static_assert (C<T> == requires { requires decltype (e)::value; });
}

/* The type of the variable is deduced.  */

template<typename T>
void
f2 (T w)
{
  auto e = w;
  const auto &r = w;
  static_assert (C<T> == requires { requires C<decltype (e)>; });
  static_assert (C<T> == requires { requires C<__remove_cvref (decltype (r))>; });
}

/* A structured binding and the variable of a range-based for loop.  */

template<typename T, typename U>
void
f3 (T w, U &a)
{
  auto [y, n] = w;
  static_assert (requires { requires C<decltype (y)>; });
  static_assert (!requires { requires C<decltype (n)>; });
  for (auto &x : a)
    static_assert (C<__remove_extent (U)>
		   == requires { requires C<__remove_cvref (decltype (x))>; });
}

/* Member templates of class templates, with a pack, where the requirement
   selects a branch.  */

template<typename T>
struct S
{
  template<typename... A>
  static int
  f (T w, A &&...)
  {
    auto e = w;
    if constexpr (requires { requires C<decltype (e)>; })
      {
	static_assert (C<T>);
	return 1;
      }
    else
      {
	static_assert (!C<T>);
	return 0;
      }
  }
};

/* The variable belongs to the enclosing template of a generic lambda.  */

template<typename T>
void
f4 (T w)
{
  auto e = w;
  auto l = [&] (auto x)
    {
      static_assert (C<T> == requires { requires C<decltype (e)>; });
      static_assert (C<decltype (x)> == requires { requires C<decltype (x)>; });
    };
  l (Y{});
  l (N{});
}

void
g ()
{
  Y ya[2];
  N na[2];
  f1 (Y{});
  f1 (N{});
  f2 (Y{});
  f2 (N{});
  f3 (W{}, ya);
  f3 (W{}, na);
  S<Y>::f (Y{});
  S<N>::f (N{});
  S<N>::f (N{}, 1);
  S<Y>::f (Y{}, 1);
  f4 (Y{});
  f4 (N{});
}
