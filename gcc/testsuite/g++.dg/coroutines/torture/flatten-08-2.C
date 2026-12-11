// { dg-do run }
// { dg-additional-options "-std=c++20" }
// A conditional expression where the arms are bit-fields and one of them
// contains an await.
#define V 2
#include "flatten-08.C"
