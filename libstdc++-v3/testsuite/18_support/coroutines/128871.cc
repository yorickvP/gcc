// Copyright (C) 2026 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License along
// with this library; see the file COPYING3.  If not see
// <http://www.gnu.org/licenses/>.

// { dg-do compile { target c++20 } }
// { dg-options "-g0" }

// PR libstdc++/128871
// The resume and destroy functions of the noop coroutine frame are called
// via __builtin_coro_resume and __builtin_coro_destroy as void(*)(void*),
// so they must have that type.
// { dg-final { scan-assembler "__frame22__dummy_resume_destroyEPv" } }

#include <coroutine>

void
test01()
{
  std::coroutine_handle<> h = std::noop_coroutine();
  h.resume();
  h.destroy();
}
