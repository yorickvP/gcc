// { dg-do run }
// { dg-additional-options "-std=c++20" }
// An await expression in the arm of a conditional expression of class type
// must only be evaluated when that arm is selected.
#define V 8
#include "flatten-07.C"
