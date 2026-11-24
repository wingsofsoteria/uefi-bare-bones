#pragma once

typedef __SIZE_TYPE__ size_t;
typedef signed long   ssize_t;
typedef signed long   ptrdiff_t;

#define NULL ((void*)0)
// safe to assume __builtin_offsetof exists since this project doesn't compile
// without clang lol
#define offsetof(t, d) __builtin_offsetof(t, d)
