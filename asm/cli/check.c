#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <inttypes.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CAPACITY = 4096 };

static void fail(const char *binary, const char *args, const char *message) {
    fprintf(stderr, "FAIL %s %s\n%s\n", binary, args, message);
    exit(1);
}

static void capture(FILE *stream, char *buffer) {
    rewind(stream);
    size_t n = fread(buffer, 1, CAPACITY, stream);
    if (ferror(stream) || n == CAPACITY || memchr(buffer, '\0', n)) {
        fputs("FAIL invalid or oversized CLI output\n", stderr);
        exit(1);
    }
    buffer[n] = '\0';
    fclose(stream);
}

static void run(char *binary, const char *args, const char *error, char *output) {
    char command[192], diagnostic[CAPACITY], *argv[16];
    char *runner = getenv("LAB_RUNNER");
    size_t count = 0;
    if (runner && *runner) argv[count++] = runner;
    argv[count++] = binary;
    if (strlen(args) >= sizeof command) fail(binary, args, "too many characters");
    strcpy(command, args);
    for (char *s = strtok(command, " "); s; s = strtok(NULL, " ")) {
        if (count + 1 >= sizeof argv / sizeof *argv) fail(binary, args, "too many arguments");
        argv[count++] = s;
    }
    argv[count] = NULL;

    FILE *out = tmpfile(), *err = tmpfile();
    if (!out || !err) fail(binary, args, strerror(errno));
    pid_t pid = fork();
    if (pid < 0) fail(binary, args, strerror(errno));
    if (!pid) {
        if (dup2(fileno(out), STDOUT_FILENO) < 0 || dup2(fileno(err), STDERR_FILENO) < 0)
            _exit(126);
        alarm(20);
        execvp(argv[0], argv);
        _exit(127);
    }
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR) fail(binary, args, strerror(errno));
    capture(out, output);
    capture(err, diagnostic);
    if (WIFSIGNALED(status))
        fail(binary, args, WTERMSIG(status) == SIGALRM ? "timeout" : "terminated by signal");
    if (!WIFEXITED(status) || WEXITSTATUS(status) != (error ? 1 : 0))
        fail(binary, args, *diagnostic ? diagnostic : "unexpected exit status");
    if (error) {
        if (*output || strncmp(diagnostic, error, strlen(error)))
            fail(binary, args, "wrong error message or nonempty stdout");
    } else if (*diagnostic) fail(binary, args, diagnostic);
}

static int valid_seed(const char *s, const char *suffix) {
    char *end;
    errno = 0;
    uintmax_t value = strtoumax(s, &end, 10);
    return *s >= '0' && *s <= '9' && !errno && value <= UINT64_MAX && !strcmp(end, suffix);
}

static int valid_rows(const char *s, const char *seed_line, int n, int64_t low, int64_t high) {
    const char *labels[] = {"a:", "b:", "max:"};
    int64_t values[3][65];
    if (n > 65 || strncmp(s, seed_line, strlen(seed_line))) return 0;
    s += strlen(seed_line);
    for (int row = 0; row < 3; ++row) {
        size_t length = strlen(labels[row]);
        if (strncmp(s, labels[row], length)) return 0;
        s += length;
        for (int i = 0; i < n; ++i) {
            if (*s++ != ' ') return 0;
            char *end;
            int64_t x = strtoll(s, &end, 10);
            if (end == s || x < low || x > high) return 0;
            values[row][i] = x;
            s = end;
        }
        if (*s++ != '\n') return 0;
    }
    for (int i = 0; i < n; ++i) {
        int64_t a = values[0][i], b = values[1][i];
        if (values[2][i] != (a > b ? a : b)) return 0;
    }
    return !*s;
}

int main(int argc, char **argv) {
    if (argc < 3 || !valid_seed(argv[1], "")) {
        fputs("usage: check SEED binary [binary ...]\n", stderr);
        return 2;
    }
    const struct { const char *mode; int n; int64_t low, high; } cases[] = {
        {"signed", 0, -2, 2}, {"unsigned", 1, 0, 0},
        {"signed", 3, INT32_MIN, INT32_MIN}, {"signed", 65, INT32_MIN, INT32_MAX},
        {"unsigned", 65, 0, UINT32_MAX}, {"unsigned", 7, UINT32_MAX, UINT32_MAX},
        {"signed", 9, -3, 3}
    };
    const char *impl[] = {"ref", "asm", "inline"};
    const char *bad[] = {
        "", "signed 1 2 1", "unsigned -1 0 1", "unsigned 1 -1 0",
        "signed 1 0 2147483648", "unsigned 2 0 4294967296",
        "signed 18446744073709551616 0 1", "signed 3x 0 1",
        "signed 1 0 1 --seed", "signed 1 0 1 --seed -1",
        "signed 1 0 1 --impl other", "signed 1 0 1 --x"
    };
    char output[CAPACITY], oracle[CAPACITY], args[160], seed_line[32];
    uint64_t seed = strtoumax(argv[1], NULL, 10);
    snprintf(seed_line, sizeof seed_line, "seed=%" PRIu64 "\n", seed);
    for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
        char base[112];
        snprintf(base, sizeof base, "%s %d %" PRId64 " %" PRId64 " --seed %" PRIu64,
                 cases[i].mode, cases[i].n, cases[i].low, cases[i].high, seed);
        for (int p = 2; p < argc; ++p) {
            for (size_t j = 0; j < sizeof impl / sizeof *impl; ++j) {
                snprintf(args, sizeof args, "%s --impl %s", base, impl[j]);
                run(argv[p], args, NULL, output);
                if (p == 2 && j == 0) {
                    if (!valid_rows(output, seed_line, cases[i].n, cases[i].low, cases[i].high))
                        fail(argv[p], args, "wrong input range, maximum or format");
                    strcpy(oracle, output);
                } else if (strcmp(oracle, output)) fail(argv[p], args, "output differs from ref");
            }
        }
        printf("PASS %s\n", base);
    }
    for (int p = 2; p < argc; ++p) {
        for (size_t i = 0; i < sizeof bad / sizeof *bad; ++i)
            run(argv[p], bad[i], "usage:", output);
        run(argv[p], "signed 18446744073709551615 0 1", "array allocation size overflows", output);
        snprintf(args, sizeof args, "signed 4097 -2 2 --seed %" PRIu64 " --quiet", seed);
        run(argv[p], args, NULL, output);
        if (strcmp(output, seed_line)) fail(argv[p], args, "wrong quiet output");
        const char *clock_args = "signed 0 0 1 --quiet";
        run(argv[p], clock_args, NULL, output);
        if (strncmp(output, "seed=", 5) || !valid_seed(output + 5, "\n"))
            fail(argv[p], clock_args, "invalid clock seed");
        printf("PASS CLI errors, quiet, clock seed: %s\n", argv[p]);
    }
    return 0;
}
