// wrap_compare.c — side-by-side ANSI methods for LONG WRAPPING progress lines
// Compile:  gcc -O2 -o wrap_compare wrap_compare.c
// Run:      narrow your terminal (<300 cols) then:
//           ./wrap_compare            # runs ALL 6 methods sequentially
//           ./wrap_compare D          # runs only method D

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <string.h>

static void slow_ms(int ms) {
    struct timespec ts = {0, ms * 1000 * 1000L};
    nanosleep(&ts, NULL);
}

static void build_line(char *buf, size_t bufsz, float pct, int gpus) {
    char proc[600] = "proc'd: ";
    char errs[400] = "errors: ";
    char temps[600] = "temps: ";
    for (int i = 0; i < gpus; i++) {
        char tmp[64];
        snprintf(tmp, sizeof(tmp), "%d (%.0f Gflop/s) %s",
                 i * 100, 10000.0f + i * 5000.0f, i < gpus - 1 ? "- " : "");
        strncat(proc, tmp, sizeof(proc) - strlen(proc) - 1);
        snprintf(tmp, sizeof(tmp), "%d %s", i % 3, i < gpus - 1 ? "- " : "");
        strncat(errs, tmp, sizeof(errs) - strlen(errs) - 1);
        snprintf(tmp, sizeof(tmp), "%d C %s", 30 + (int)(i * 3.5f + pct),
                 i < gpus - 1 ? "- " : "");
        strncat(temps, tmp, sizeof(temps) - strlen(temps) - 1);
    }
    snprintf(buf, bufsz, "%.1f%%  %s  %s  %s", pct, proc, errs, temps);
}

static void run_method(char code, int gpus, int duration_steps) {
    const char *desc;
    switch (code) {
    case 'A': desc = "A  \\r  only  (original gpu-burn)";        break;
    case 'B': desc = "B  \\r\\033[K  (erase current line)";        break;
    case 'C': desc = "C  \\r\\033[J  (erase to end of display)";  break;
    case 'D': desc = "D  \\033[2J\\033[H  (clear screen + home)"; break;
    case 'E': desc = "E  pad 500 spaces + \\033[K";                break;
    case 'F': desc = "F  \\r + up 10 lines + \\033[K each + down 10"; break;
    default:  desc = "?"; break;
    }

    // Header banner — stays above the refresh area
    printf("\n===== METHOD %s =====\n", desc);
    printf("Watch the progress line below — does it CLEANLY OVERWRITE?\n");
    printf("(If terminal is wide, make it narrower and rerun.)\n\n");
    fflush(stdout);
    slow_ms(1200);

    for (int step = 0; step < duration_steps; step++) {
        float pct = step * 2.0f;
        if (pct > 100) pct = 0;
        char line[2048];
        build_line(line, sizeof(line), pct, gpus);

        switch (code) {
        case 'A': printf("\r%s", line); break;
        case 'B': printf("\r\033[K%s", line); break;
        case 'C': printf("\r\033[J%s", line); break;
        case 'D': printf("\033[2J\033[H%s", line); break;
        case 'E': printf("\r\033[K%-600s\033[K%s", "", line); break;
        case 'F': {
            // go up 10 lines, clear each, come back down, then print
            printf("\033[10A");
            for (int i = 0; i < 10; i++) printf("\r\033[K\033[B");
            // now cursor is 10 lines below start; go back up 10
            printf("\033[10A\r\033[K%s", line);
            break;
        }
        }
        fflush(stdout);
        slow_ms(80);
    }

    // End method — leave a blank line, move on
    printf("\n\n----- END METHOD %c -----\n", code);
    fflush(stdout);
    slow_ms(1500);
}

int main(int argc, char **argv) {
    int gpus = 9;
    if (argc > 1 && strlen(argv[1]) == 1 && strchr("ABCDEF", argv[1][0])) {
        run_method(argv[1][0], gpus, 80);
        return 0;
    }
    // run all 6 sequentially
    char all[] = "ABCDEF";
    for (int i = 0; i < 6; i++) run_method(all[i], gpus, 60);
    printf("\n\nAll done.\n");
    return 0;
}
