/* licenses.h - the licenses the panel shows (delivery 112; licenses/README.md:
   "A screen or a page is to be made from [index.txt], not from a list in
   code"): the list "System", "Licenses" has (menu.c) and, for each, the text
   the page of text shows (textui.c). NOT product code.

   licenses_data.h, which licenses.c alone takes in, IS MADE BY
   tools/make_licenses.py from licenses/index.txt and the texts it names, and
   kept in the repository as portal_page.h is - the owner's build runs no
   Python. AFTER ANYTHING IN licenses/ HAS CHANGED: `python3
   tools/make_licenses.py` at the repository's top. All of it is const: in the
   firmware's flash, some 103 KB, none of it in memory. */

#ifndef LICENSES_H
#define LICENSES_H

#include <stdbool.h>

#include "textui.h"

/* A license. */
typedef struct {
    /* Whose it is, as index.txt names it. */
    const char *name;
    /* It must be shown (index.txt's "must"), not only may be. */
    bool must;
    /* The pieces of its page, and how many: its name and kind, then its texts. */
    int n;
    /* As said. */
    textui_part_t parts[TEXTUI_PARTS];
} license_t;

/* How many there are. */
int licenses_count(void);

/* License i (0 to licenses_count() - 1), in index.txt's order; NULL for any
   other i. */
const license_t *licenses_at(int i);

#endif
