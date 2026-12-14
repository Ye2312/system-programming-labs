#include "io.h"
#include "layout.h"

#include <stdlib.h>

static int load(LabInput *in, int argc, char **argv) {
#if defined(INPUT_random)
    return generate_arrays(in, argc, argv);
#elif defined(INPUT_stdin)
    (void)argv;
    return argc == 1 && read_arrays(in, stdin);
#else
    if (argc != 2)
        return 0;
    FILE *file = fopen(argv[1], "r");
    if (!file) {
        perror(argv[1]);
        return 0;
    }
    int success = read_arrays(in, file);
    return fclose(file) == 0 && success;
#endif
}

#if LOG_ENABLED
static void progress(size_t done, void *ctx) {
    const LabInput *in = ctx;
    fprintf(stderr, "processed %zu/%zu\n", done, in->n);
}
#endif

int main(int argc, char **argv) {
    LabInput input = {.tag = LAB_TAG, .is_signed = SIGNED_MODE};
    if (!load(&input, argc, argv)) {
#if defined(INPUT_random)
        fprintf(stderr, "Expected %s [N [SEED]], with nonnegative integers\n", argv[0]);
#elif defined(INPUT_stdin)
        fputs("Expected N and two arrays of N integers on standard input\n", stderr);
#else
        fprintf(stderr, "Expected %s FILE with N and two arrays of N integers\n", argv[0]);
#endif
        free(input.out);
        return EXIT_FAILURE;
    }
    LabProgress notify = NULL;
#if LOG_ENABLED
    notify = progress;
#endif
    LabResult result = SOLVER(&input, notify, &input);
    int success = result.status == LAB_OK && print_arrays(&input);
    free(input.out);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
