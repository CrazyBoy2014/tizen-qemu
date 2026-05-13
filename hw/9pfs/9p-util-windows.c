/*
 * 9p utilities (Windows Implementation)
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 */

#include "qemu/osdep.h"
#include "qemu/xattr.h"
#include "qapi/error.h"
#include "qemu/error-report.h"
#include "9p-util.h"

/*
 * Windows doesn't support extended attributes in the same way as POSIX systems.
 * These functions return ENOTSUP (operation not supported) to indicate that
 * extended attributes are not available on Windows.
 */

ssize_t fgetxattrat_nofollow(int dirfd, const char *filename, const char *name,
                             void *value, size_t size)
{
    errno = ENOTSUP;
    return -1;
}

ssize_t flistxattrat_nofollow(int dirfd, const char *filename,
                              char *list, size_t size)
{
    errno = ENOTSUP;
    return -1;
}

ssize_t fremovexattrat_nofollow(int dirfd, const char *filename,
                                const char *name)
{
    errno = ENOTSUP;
    return -1;
}

int fsetxattrat_nofollow(int dirfd, const char *filename, const char *name,
                         void *value, size_t size, int flags)
{
    errno = ENOTSUP;
    return -1;
}

/*
 * Windows implementation of mknodat functionality.
 * Windows doesn't have a direct equivalent to mknodat, so we implement
 * a wrapper using Windows APIs.
 */
int qemu_mknodat(int dirfd, const char *filename, mode_t mode, dev_t dev)
{
    /* For regular files, we can use a similar approach to the Darwin implementation */
    if (S_ISREG(mode) || !(mode & S_IFMT)) {
        int fd = openat_file(dirfd, filename, O_CREAT, mode);
        if (fd == -1) {
            return fd;
        }
        close(fd);
        return 0;
    }
    
    /* For other file types, Windows has limited support */
    /* Sockets, FIFOs, and device files are not directly supported on Windows */
    errno = ENOTSUP;
    return -1;
}