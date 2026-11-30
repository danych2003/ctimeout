// SPDX-License-Identifier: MIT
#define _GNU_SOURCE
#include <signal.h>
#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "timeout.h"

static bool is_help_command(int argc, char *argv[]) {
    return argc == 2 && strcmp(argv[1], "--help") == 0;
}

static void print_help(void) {
    printf("Usage: ctimeout [-s SIG] SECONDS COMMAND [ARG...]\n");
    printf("       ctimeout --help\n");
    printf("Send SIG (default TERM) after SECONDS, then KILL after one more second if needed.\n");
}

static int parse_signal(const char *text) {
    char *end;
    long number = strtol(text, &end, 10);
    if (end != text && *end == '\0') {
        if (number > 0 && number <= SIGRTMAX &&
            (number >= SIGRTMIN || sigabbrev_np((int)number) != NULL)) {
            return (int)number;
        }
        return -1;
    }

    if (strncasecmp(text, "SIG", 3) == 0) {
        text += 3;
    }
    for (int sig = 1; sig < SIGRTMIN; ++sig) {
        const char *name = sigabbrev_np(sig);
        if (name && strcasecmp(text, name) == 0) {
            return sig;
        }
    }
    return -1;
}

typedef enum {
    VALIDATION_OK,
    ERROR_MISSING_ARGUMENTS,
    ERROR_MISSING_COMMAND,
    ERROR_INVALID_SECONDS,
    ERROR_SECONDS_OUT_OF_RANGE
} ValidationResult;

static void reset_errno(void) {
    errno = 0;
}

static ValidationResult validate_params(const int argc, char *argv[], long *seconds) {
    if (argc == 1) {
        return ERROR_MISSING_ARGUMENTS;
    }

    if (argc == 2) {
        return ERROR_MISSING_COMMAND;
    }

    char *end;
    reset_errno();

    *seconds = strtol(argv[1], &end, 10);

    if (errno == ERANGE) {
        return ERROR_SECONDS_OUT_OF_RANGE;
    }
    if (errno != 0 || end == argv[1] || *end != '\0' || 0 >= *seconds) {
        return ERROR_INVALID_SECONDS;
    }
    return VALIDATION_OK;
}

static void print_error(const ValidationResult validation_result) {
    const char *err_str;

    switch (validation_result) {
        case ERROR_MISSING_ARGUMENTS:
            err_str = "Missing arguments";
            break;
        case ERROR_MISSING_COMMAND:
            err_str = "Missing command";
            break;
        case ERROR_INVALID_SECONDS:
            err_str = "Invalid seconds";
            break;
        case ERROR_SECONDS_OUT_OF_RANGE:
            err_str = "Seconds out of range";
            break;
        default:
            err_str = "Unknown error";
            break;
    }

    fprintf(stderr, "Program interrupted with error code: %s\n", err_str);
}

int main(int argc, char *argv[]) {
    if (is_help_command(argc, argv)) {
        print_help();
        return 0;
    }

    int sig = SIGTERM;
    if (argc > 1 && strcmp(argv[1], "-s") == 0) {
        if (argc < 3 || (sig = parse_signal(argv[2])) == -1) {
            fprintf(stderr, "Expected a valid signal after -s\n");
            return 1;
        }
        argc -= 2;
        argv += 2;
    }

    long seconds;

    const ValidationResult result = validate_params(argc, argv, &seconds);

    if (result != VALIDATION_OK) {
        print_error(result);
        return 1;
    }

    return run_command(argv + 2, seconds, sig);
}
