#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static bool is_help_command(int argc, const char *argv[]) {
    return argc == 2 && strcmp(argv[1], "--help") == 0;
}

void static print_help() {
    printf("Usage: ctimeout SECONDS COMMAND [ARG...]\n");
    printf("       ctimeout --help\n");
    printf("Run COMMAND with a timeout of SECONDS.\n");
}

typedef enum {
    VALIDATION_OK,
    ERROR_MISSING_ARGUMENTS,
    ERROR_MISSING_COMMAND,
    ERROR_INVALID_SECONDS,
    ERROR_SECONDS_OUT_OF_RANGE
} ValidationResult;

static void reset_errno() {
    errno = 0;
}

static ValidationResult validate_params(const int argc, const char *argv[], long *seconds) {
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
    if (errno != 0 || end == argv[1] ||*end != '\0' || 0 >= *seconds) {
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

int main(const int argc, const char *argv[]) {
    if (is_help_command(argc, argv)) {
        print_help();
        return 0;
    }

    long seconds;

    const ValidationResult result = validate_params(argc, argv, &seconds);

    if (result != VALIDATION_OK) {
        print_error(result);
        return 1;
    }

    return 0;
}