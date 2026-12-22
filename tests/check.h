#pragma once

#include <cstdio>
#include <cstdlib>

#define CHECK(expression)                                           \
    do {                                                            \
        if (!(expression)) {                                        \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #expression); \
            std::exit(1);                                           \
        }                                                           \
    } while (0)
