#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "simulation.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <passenger_count>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *end;
    errno = 0;
    long count = strtol(argv[1], &end, 10);

    if (errno == ERANGE || end == argv[1] || *end != '\0' ||
        count < 1 || count > MAX_PASSENGERS) {
        fprintf(stderr,
                "Passenger count must be an integer between 1 and %d.\n",
                MAX_PASSENGERS);

        return EXIT_FAILURE;
    }

    return run_simulation((int)count);
}