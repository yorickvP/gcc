// { dg-do run }
// { dg-additional-options "-std=c++20 -Wno-pedantic" }
// A statement expression that does not contain an await is evaluated as a
// unit: its temporaries are destroyed at the end of the statement that they
// belong to, in the scope of the variables that it declares.
#define V 2
#include "flatten-06.C"
