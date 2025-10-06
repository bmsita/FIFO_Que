

#include "fifo_common.h"

static const char *fifo_path = NULL;

void handle_sigint(int sig) {
    (void)sig;
    exit(1);
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input-file> <fifo-path>\n", argv[0]);
        return 2;
    }

    const char *infile = argv[1];
    fifo_path = argv[2];

    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigint);

    if (create_fifo_if_needed(fifo_path) < 0) return 3;

    int infd = open(infile, O_RDONLY);
    if (infd == -1) {
        perror("open input file");
        return 4;
    }

    // Will block until reader connects
    int fd = open(fifo_path, O_WRONLY);
    if (fd == -1) {
        perror("open fifo for writing");
        close(infd);
        return 5;
    }

    char *buf = malloc(BUF_SIZE);
    if (!buf) {
        perror("malloc");
        close(infd);
        close(fd);
        return 6;
    }

    ssize_t r, w;
    uint64_t total = 0;
    while ((r = read(infd, buf, BUF_SIZE)) > 0) {
        char *p = buf;
        ssize_t left = r;
        while (left > 0) {
            w = write(fd, p, left);
            if (w == -1) {
                if (errno == EINTR) continue;
                perror("write fifo");
                free(buf);
                close(infd);
                close(fd);
                return 7;
            }
            left -= w;
            p += w;
            total += w;
        }
    }
    if (r == -1) perror("read input");

    free(buf);
    close(infd);
    close(fd);

    printf("Sender: transferred %lu bytes.\n", (unsigned long)total);
    return 0;
}
