#ifndef SP_LAB_ABI_H
#define SP_LAB_ABI_H

#include "lab.h"

uint64_t abi_invoke(LabSolver solver, const LabInput *input, LabProgress progress, void *ctx);
void hostile_callback(size_t done, void *ctx);
void record_progress(size_t done, void *ctx, unsigned abi_error);

#endif
