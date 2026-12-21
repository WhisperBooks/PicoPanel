/* licenses.c - the licenses the panel shows (licenses.h). NOT product code. */

#include <stddef.h>

#include "licenses.h"
#include "licenses_data.h"

/* How many (licenses.h). */
int licenses_count(void) {
    return (int)(sizeof license_list / sizeof license_list[0]);
}

/* One of them (licenses.h). */
const license_t *licenses_at(int i) {
    return i >= 0 && i < licenses_count() ? &license_list[i] : NULL;
}
