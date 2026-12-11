// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A default member initializer that refers to the object being initialized
// cannot be evaluated separately from the aggregate initializer.
#define ALSO_N3
#include "flatten-03.C"
