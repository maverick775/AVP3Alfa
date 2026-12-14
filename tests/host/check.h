#ifndef CHECK_H
#define CHECK_H
#include <stdio.h>
static int g_fail = 0, g_pass = 0;
#define CHECK(c) do { if (c) g_pass++; else { g_fail++; printf("FALLO %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define DONE() (printf("%d ok, %d fallos\n", g_pass, g_fail), g_fail ? 1 : 0)
#endif
