
#ifndef FIFO_COMMON_H
#define FIFO_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>

#define BUF_SIZE (64 * 1024)   // 64 KB buffer

// Create FIFO if not present; return 1 if created, 0 if existed, -1 on error.
static inline int create_fifo_if_needed(const char *path) {
    struct stat st;
    if (stat(path, &st) == -1) {
        if (errno == ENOENT) {
            if (mkfifo(path, 0666) == -1) {
                perror("mkfifo");
                return -1;
            }
            return 1; // created
        } else {
            perror("stat");
            return -1;
        }
    } else {
        if (!S_ISFIFO(st.st_mode)) {
            fprintf(stderr, "Error: %s exists and is not a FIFO\n", path);
            return -1;
        }
        return 0; // already exists
    }
}

#endif // FIFO_COMMON_H
