// worm — phase 0 skeleton. Modules land in phases 1–5.
// This file exists so the CMake target builds.
#include <stdio.h>
#include "config.h"

int discover_run(const char *ifname);

int main(void) {
    fprintf(stderr, "[worm] phase 1 — discovery\n");
    int rc = discover_run(LAB_IFACE);
    fprintf(stderr, "[worm] discover_rc=%d\n", rc);
    return rc == 0 ? 0 : 1;
}