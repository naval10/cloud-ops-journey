/*
 * ls_private.c - list one fixed directory with the binary owner's rights.
 *
 * Install as a setuid binary owned by ryan. Any user who runs it gets
 * ryan's access for exactly one operation: opening /srv/setuid/private.
 * Privileges are dropped permanently right after that, before any output.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>

int main(void)
{
    const char *target = "/srv/setuid/private";
    uid_t real = getuid();
    uid_t effective = geteuid();

    /* The only step that needs the owner's rights. */
    DIR *dir = opendir(target);
    int open_err = errno;

    /* Drop privileges permanently: real, effective and saved UID all
     * become the caller's, so the process can never switch back. */
    if (setresuid(real, real, real) != 0) {
        perror("setresuid");
        return 1;
    }

    if (!dir) {
        errno = open_err;
        perror(target);
        return 1;
    }

    printf("Started as real UID %d, effective UID %d\n", (int)real, (int)effective);
    printf("Now running as UID %d (privileges dropped)\n", (int)geteuid());
    printf("Contents of %s:\n", target);

    /* The open handle still works after the drop. */
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.' &&
            (entry->d_name[1] == '\0' ||
             (entry->d_name[1] == '.' && entry->d_name[2] == '\0')))
            continue; /* skip . and .. */
        printf("  %s\n", entry->d_name);
    }

    closedir(dir);
    return 0;
}
