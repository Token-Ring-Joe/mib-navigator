/* The fallback formatter must retain pointer bits on LLP64 as well as LP64. */
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snprintf.h"

int main(void)
{
    uintptr_t value = UINT32_C(0x89abcdef);
    char expected[2 * sizeof(uintptr_t) + 1];
    char *actual = NULL;
    if (sizeof(uintptr_t) > 4)
        value |= (uintptr_t)UINT64_C(0x1234567800000000);
    snprintf(expected, sizeof(expected), "%" PRIXPTR, value);
    int length = asnprintf(&actual, sizeof(expected), "%p", (void *)value);
    int failed = !actual || length != (int)strlen(expected) || strcmp(actual, expected);
    if (failed) fprintf(stderr, "Fallback pointer formatting lost address bits\n");
    free(actual);
    return failed ? 1 : 0;
}
