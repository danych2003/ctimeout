// SPDX-License-Identifier: MIT
// ChatGPT helped implement signal handling.
#include "timeout.h"

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int kill_and_wait(pid_t pid, int exit_code) {
    // ESRCH means the target no longer exists. See https://man7.org/linux/man-pages/man2/kill.2.html
    if (kill(pid, SIGKILL) == -1 && errno != ESRCH) {
        perror("kill");
        return 1;
    }
    while (waitpid(pid, NULL, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return 1;
        }
    }
    return exit_code;
}

int run_command(char *args[], long seconds, int sig) {
    // Measure elapsed time across wall-clock changes. See https://man7.org/linux/man-pages/man2/clock_gettime.2.html
    struct timespec start;
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime");
        return 1;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        execvp(args[0], args);
        int code = errno == ENOENT ? 127 : 126;
        perror(args[0]);
        _exit(code);
    }

    const struct timespec poll_interval = { .tv_nsec = 10000000L }; // 10 ms
    bool timed_out = false;
    while (true) {
        int status;
        pid_t result = waitpid(pid, &status, WNOHANG);
        if (result == pid) {
            if (timed_out) {
                return 124;
            }
            return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
        }
        if (result == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("waitpid");
            return 1;
        }

        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now) == -1) {
            perror("clock_gettime");
            return kill_and_wait(pid, 1);
        }
        time_t elapsed = now.tv_sec - start.tv_sec;
        if (now.tv_nsec < start.tv_nsec) {
            --elapsed;
        }
        if (elapsed >= seconds) {
            if (timed_out || sig == SIGKILL) {
                return kill_and_wait(pid, 124);
            }
            if (kill(pid, sig) == -1 && errno != ESRCH) {
                perror("kill");
                return kill_and_wait(pid, 1);
            }
            timed_out = true;
            start = now;
            seconds = 1;
        }
        nanosleep(&poll_interval, NULL);
    }
}
