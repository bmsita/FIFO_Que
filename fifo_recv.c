
#include "fifo_common.h"

static const char *fifo_path = NULL;
static int created_by_me = 0;

void cleanup_and_exit(int code) {
    if (created_by_me && fifo_path) {
        unlink(fifo_path);
    }
    exit(code);
}

void handle_sigint(int sig) {
    (void)sig;
    cleanup_and_exit(1);
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <output-file> <fifo-path>\n", argv[0]);
        return 2;
    }

    const char *outfile = argv[1];
    fifo_path = argv[2];

    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigint);

    int created = create_fifo_if_needed(fifo_path);
    if (created < 0) return 3;
    if (created == 1) created_by_me = 1;

    // Block until writer connects
    int fd = open(fifo_path, O_RDONLY);
    if (fd == -1) {
        perror("open fifo for reading");
        cleanup_and_exit(4);
    }

    int outfd = open(outfile, O_CREAT | O_WRONLY | O_TRUNC, 0666);
    if (outfd == -1) {
        perror("open output file");
        close(fd);
        cleanup_and_exit(5);
    }

    char *buf = malloc(BUF_SIZE);
    if (!buf) {
        perror("malloc");
        close(fd);
        close(outfd);
        cleanup_and_exit(6);
    }

    ssize_t r, w;
    uint64_t total = 0;
    while ((r = read(fd, buf, BUF_SIZE)) > 0) {
        char *p = buf;
        ssize_t left = r;
        while (left > 0) {
            w = write(outfd, p, left);
            if (w == -1) {
                if (errno == EINTR) continue;
                perror("write output");
                free(buf);
                close(fd);
                close(outfd);
                cleanup_and_exit(7);
            }
            left -= w;
            p += w;
            total += w;
        }
    }
    if (r == -1) perror("read fifo");

    free(buf);
    close(fd);
    close(outfd);

    printf("Receiver: wrote %lu bytes to '%s'.\n", (unsigned long)total, outfile);

    if (created_by_me) {
        unlink(fifo_path);
        printf("Receiver: removed FIFO '%s'\n", fifo_path);
    }

    return 0;
}
