#ifndef MAX9_IO_H
#define MAX9_IO_H

#include <stdio.h>
#include "lab.h"

int read_arrays(LabInput *in, FILE *file);
int generate_arrays(LabInput *in, int argc, char **argv);
int print_arrays(const LabInput *in);

#endif
