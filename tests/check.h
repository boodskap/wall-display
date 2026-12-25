#pragma once
#include <stdio.h>
static int failures = 0;
#define CHECK(what) do { if (!(what)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #what); failures++; } } while (0)
#define SAME(is, wanted) do { const std::string a = (is), b = (wanted); if (a != b) { printf("%s:%d: \"%s\" and not \"%s\"\n", __FILE__, __LINE__, a.c_str(), b.c_str()); failures++; } } while (0)
