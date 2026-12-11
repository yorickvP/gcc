// { dg-do run }
// { dg-additional-options "-std=c++20" }
// An operand that has a trivially-copyable class type, or a pointer to member
// function type, and is evaluated before a later await expression.
#define V 1
#include "flatten-02.C"
