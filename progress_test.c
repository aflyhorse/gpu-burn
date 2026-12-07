// progress_test.c — width-truncate + pad + \r only (NO ANSI escape)
// Compile: gcc -O2 -o progress_test progress_test.c
// Run:     ./progress_test            # in your terminal
//          stty cols 80; ./progress_test   # force narrow

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <sys/ioctl.h>

static int term_width(void) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0)
        return ws.ws_col;
    const char *c = getenv("COLUMNS");
    if (c && atoi(c) > 0)
        return atoi(c);
    return 80;
}

static void slow_ms(int ms) {
    struct timespec ts = {0, ms * 1000 * 1000L};
    nanosleep(&ts, NULL);
}

static void build_line(char *buf, size_t bufsz, float pct, int gpus) {
    int n = snprintf(buf, bufsz, "%.1f%%  proc'd: ", pct);
    for (int i = 0; i < gpus; i++)
        n += snprintf(buf + n, bufsz - n, "%d (%.0f Gflop/s)%s",
                      i * 100, 10000.0f + i * 5000.0f,
                      i < gpus - 1 ? " - " : "");
    n += snprintf(buf + n, bufsz - n, "  errors: ");
    for (int i = 0; i < gpus; i++)
        n += snprintf(buf + n, bufsz - n, "%d%s", i % 3,
                      i < gpus - 1 ? "-" : "");
    n += snprintf(buf + n, bufsz - n, "  temps: ");
    for (int i = 0; i < gpus; i++)
        n += snprintf(buf + n, bufsz - n, "%d C%s",
                      30 + (int)(i * 3.5f + pct), i < gpus - 1 ? " - " : "");
}

int main(int argc, char **argv) {
    int gpus = argc > 1 ? atoi(argv[1]) : 9;
    int w = term_width();
    int maxlen = w - 1;

    printf("isatty=%d  width=%d  maxlen=%d  gpus=%d\n",
           isatty(STDOUT_FILENO), w, maxlen, gpus);
    fflush(stdout);
    slow_ms(800);

    char line[8192];
    for (int step = 0; step < 120; step++) {
        float pct = step * 1.0f;
        if (pct > 100) pct = 0;
        build_line(line, sizeof(line), pct, gpus);

        int len = (int)strlen(line);
        if (len > maxlen) {
            if (maxlen > 3) {
                line[maxlen - 3] = '.';
                line[maxlen - 2] = '.';
                line[maxlen - 1] = '.';
                line[maxlen] = '\0';
            } else {
                line[maxlen > 0 ? maxlen : 0] = '\0';
            }
        }
        int cur = (int)strlen(line);

        // \r + truncated content + pad spaces to maxlen (erases leftovers)
        fputc('\r', stdout);
        fwrite(line, 1, cur, stdout);
        for (int k = cur; k < maxlen; k++)
            fputc(' ', stdout);
        fflush(stdout);
        slow_ms(60);
    }
    fputc('\n', stdout);
    printf("done.\n");
    return 0;
}
