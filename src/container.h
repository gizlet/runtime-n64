#ifndef GIZLET_N64_CONTAINER_H
#define GIZLET_N64_CONTAINER_H

#include "cli.h"

/* Executes RetroArch + Mupen64Plus-Next GLES3 inside private mount + PID namespaces. */
int run_n64_container(const RunConfig *cfg);

#endif
