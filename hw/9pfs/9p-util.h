/*
 * 9p utilities
 *
 * Copyright IBM, Corp. 2017
 *
 * Authors:
 *  Greg Kurz <groug@kaod.org>
 *
 * This work is licensed under the terms of the GNU GPL, version 2 or later.
 * See the COPYING file in the top-level directory.
 */

#ifndef QEMU_9P_UTIL_H
#define QEMU_9P_UTIL_H

#include "qemu/error-report.h"
#include "dirent.h"

#ifdef _WIN32
#include "tizen/src/resources_win32.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <windows.h>
#include <errno.h>
/* Windows implementation - extract dev info differently */
#define major(dev) (((dev) >> 16) & 0xFFFF)
#define minor(dev) ((dev) & 0xFFFF)

#ifndef AT_FDCWD
#define AT_FDCWD (-100)
#endif

#ifndef AT_SYMLINK_NOFOLLOW
#define AT_SYMLINK_NOFOLLOW 0x100
#endif

#ifndef AT_REMOVEDIR
#define AT_REMOVEDIR 0x200
#endif

#ifndef AT_EMPTY_PATH
#define AT_EMPTY_PATH 0x1000
#endif


#else
#include <sys/sysmacros.h>
#endif


#ifdef O_PATH
#define O_PATH_9P_UTIL O_PATH
#else
#define O_PATH_9P_UTIL 0
#endif

#if !defined(CONFIG_LINUX)

/*
 * Generates a Linux device number (a.k.a. dev_t) for given device major
 * and minor numbers.
 *
 * To be more precise: it generates a device number in glibc's format
 * (MMMM_Mmmm_mmmM_MMmm, 64 bits) actually, which is compatible with
 * Linux's format (mmmM_MMmm, 32 bits), as described in <bits/sysmacros.h>.
 */
static inline uint64_t makedev_dotl(uint32_t dev_major, uint32_t dev_minor)
{
    uint64_t dev;

    // from glibc sysmacros.h:
    dev  = (((uint64_t) (dev_major & 0x00000fffu)) <<  8);
    dev |= (((uint64_t) (dev_major & 0xfffff000u)) << 32);
    dev |= (((uint64_t) (dev_minor & 0x000000ffu)) <<  0);
    dev |= (((uint64_t) (dev_minor & 0xffffff00u)) << 12);
    return dev;
}

#endif

/*
 * Converts given device number from host's device number format to Linux
 * device number format. As both the size of type dev_t and encoding of
 * dev_t is system dependent, we have to convert them for Linux guests if
 * host is not running Linux.
 */
static inline uint64_t host_dev_to_dotl_dev(dev_t dev)
{
#ifdef CONFIG_LINUX
    return dev;
#else
    return makedev_dotl(major(dev), minor(dev));
#endif
}

/* Translates errno from host -> Linux if needed */
static inline int errno_to_dotl(int err) {
#if defined(CONFIG_LINUX)
    /* nothing to translate (Linux -> Linux) */
#elif defined(CONFIG_DARWIN)
    /*
     * translation mandatory for macOS hosts
     *
     * FIXME: Only most important errnos translated here yet, this should be
     * extended to as many errnos being translated as possible in future.
     */
    if (err == ENAMETOOLONG) {
        err = 36; /* ==ENAMETOOLONG on Linux */
    } else if (err == ENOTEMPTY) {
        err = 39; /* ==ENOTEMPTY on Linux */
    } else if (err == ELOOP) {
        err = 40; /* ==ELOOP on Linux */
    } else if (err == ENOATTR) {
        err = 61; /* ==ENODATA on Linux */
    } else if (err == ENOTSUP) {
        err = 95; /* ==EOPNOTSUPP on Linux */
    } else if (err == EOPNOTSUPP) {
        err = 95; /* ==EOPNOTSUPP on Linux */
    }
#elif defined(CONFIG_WIN32)
    /*
     * translation mandatory for Windows hosts
     */
    switch (err) {
    case ELOOP:
        err = 40; /* ==ELOOP on Linux */
        break;
    case ENAMETOOLONG:
        err = 36; /* ==ENAMETOOLONG on Linux */
        break;
    case ENOTEMPTY:
        err = 39; /* ==ENOTEMPTY on Linux */
        break;
    case ENOTSUP:
        err = 95; /* ==EOPNOTSUPP on Linux */
        break;
    case EOPNOTSUPP:
        err = 95; /* ==EOPNOTSUPP on Linux */
        break;
    default:
        break;
    }
#else
#error Missing errno translation to Linux for this host system
#endif
    return err;
}

#ifdef CONFIG_DARWIN
#define qemu_fgetxattr(...) fgetxattr(__VA_ARGS__, 0, 0)
#else
#define qemu_fgetxattr fgetxattr
#endif

#ifdef CONFIG_WIN32
#include <io.h>

static int __attribute__((unused)) win_openat(int dirfd, const char *pathname, int flags, ...)
{
    // When O_DIRECTORY is requested, we must verify the path is a directory
    // since Windows doesn't have this flag
    if (flags & O_DIRECTORY) {
        struct stat st;
        // Use stat to check if path exists and is a directory
        if (stat(pathname, &st) != 0) {
            // stat failed, return the error from errno set by stat
            return -1;
        }
        // Check if it's actually a directory
        if (!S_ISDIR(st.st_mode)) {
            errno = ENOTDIR;
            return -1;
        }
        // If we get here, it's a directory as required by O_DIRECTORY
    }
    
    // Remove unsupported flags and call Windows open()
    int win_flags = flags & ~(O_DIRECTORY | O_NOFOLLOW);
    return open(pathname, win_flags);
}

static int __attribute__((unused)) win_renameat(int olddirfd, const char *oldpath, 
                     int newdirfd, const char *newpath) {
    
    wchar_t old_wpath[MAX_PATH];
    wchar_t new_wpath[MAX_PATH];
    
    MultiByteToWideChar(CP_UTF8, 0, oldpath, -1, old_wpath, MAX_PATH);
    MultiByteToWideChar(CP_UTF8, 0, newpath, -1, new_wpath, MAX_PATH);
    
    if (MoveFileExW(old_wpath, new_wpath, MOVEFILE_REPLACE_EXISTING)) {
        return 0;
    } else {
        // Map Windows error codes to POSIX errno
        switch (GetLastError()) {
            case ERROR_FILE_NOT_FOUND:
                errno = ENOENT;
                break;
            case ERROR_ACCESS_DENIED:
                errno = EACCES;
                break;
            // Add more mappings as needed
            default:
                errno = EIO;
        }
        return -1;
    }
}

static int __attribute__((unused)) win_unlinkat(int dirfd, const char *pathname, int flags) {
    // Handle relative paths with dirfd
    char full_path[MAX_PATH];
    HANDLE hFind;
    WIN32_FIND_DATA findData;
    
    // Validate input
    if (!pathname) {
        errno = EINVAL;
        return -1;
    }
    
    // If pathname is absolute, dirfd is ignored
    if (pathname[0] == '/' || pathname[0] == '\\' || 
        (strlen(pathname) >= 2 && pathname[1] == ':')) {
        // Use pathname directly for absolute paths
        strncpy(full_path, pathname, MAX_PATH - 1);
        full_path[MAX_PATH - 1] = '\0';
    } else {
        // Handle relative path
        if (dirfd == AT_FDCWD) {
            // Use current working directory
            if (GetCurrentDirectoryA(MAX_PATH, full_path) == 0) {
                errno = ENOENT;
                return -1;
            }
            strncat(full_path, "\\", MAX_PATH - strlen(full_path) - 1);
            strncat(full_path, pathname, MAX_PATH - strlen(full_path) - 1);
        } else {
            // For a proper implementation with dirfd, we would need to track
            // directory handles. In this simplified version, we'll treat
            // any other dirfd as an error since we can't resolve it properly.
            // A full implementation would require maintaining a mapping of
            // dirfd to directory paths.
            if (dirfd < 0) {
                errno = EBADF;
                return -1;
            }
            
            // Use current working directory for this simplified implementation
            if (GetCurrentDirectoryA(MAX_PATH, full_path) == 0) {
                errno = ENOENT;
                return -1;
            }
            strncat(full_path, "\\", MAX_PATH - strlen(full_path) - 1);
            strncat(full_path, pathname, MAX_PATH - strlen(full_path) - 1);
        }
    }
    
    // Check if the path exists
    hFind = FindFirstFileA(full_path, &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        errno = ENOENT;
        return -1;
    }
    FindClose(hFind);
    
    // Check if we're dealing with a directory
    int is_dir = (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
    
    // Handle flags
    if (flags & AT_REMOVEDIR) {
        // Remove directory
        if (!is_dir) {
            errno = ENOTDIR;
            return -1;
        }
        
        if (RemoveDirectoryA(full_path) == 0) {
            // Map common Windows errors to POSIX errors
            DWORD err = GetLastError();
            switch (err) {
                case ERROR_DIR_NOT_EMPTY:
                    errno = ENOTEMPTY;
                    break;
                case ERROR_FILE_NOT_FOUND:
                case ERROR_PATH_NOT_FOUND:
                    errno = ENOENT;
                    break;
                case ERROR_ACCESS_DENIED:
                    errno = EACCES;
                    break;
                default:
                    errno = EIO;
            }
            return -1;
        }
    } else {
        // Remove file (or symlink)
        if (is_dir) {
            errno = EPERM;  // Directories require AT_REMOVEDIR flag
            return -1;
        }
        
        // Handle symbolic links - Windows doesn't have the same concept,
        // but we can try to delete normally
        if (flags & AT_SYMLINK_NOFOLLOW) {
            // On Windows, we can't easily distinguish symlinks from regular files
            // in this simplified implementation, so we just delete the file
        }
        
        if (DeleteFileA(full_path) == 0) {
            // Map common Windows errors to POSIX errors
            DWORD err = GetLastError();
            switch (err) {
                case ERROR_FILE_NOT_FOUND:
                case ERROR_PATH_NOT_FOUND:
                    errno = ENOENT;
                    break;
                case ERROR_ACCESS_DENIED:
                    errno = EACCES;
                    break;
                case ERROR_SHARING_VIOLATION:
                    errno = EBUSY;
                    break;
                default:
                    errno = EIO;
            }
            return -1;
        }
    }
    
    return 0;
}

static int __attribute__((unused)) win32_fstatat_convert_errno(DWORD win_err)
{
    switch (win_err) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
        return ENOENT;
    case ERROR_ACCESS_DENIED:
        return EACCES;
    case ERROR_SHARING_VIOLATION:
        return EBUSY;
    case ERROR_FILE_EXISTS:
    case ERROR_ALREADY_EXISTS:
        return EEXIST;
    case ERROR_INVALID_PARAMETER:
    case ERROR_BAD_PATHNAME:
        return EINVAL;
    default:
        return EIO;
    }
}

static void __attribute__((unused)) win32_filetime_to_time_t(const FILETIME *ft, time_t *time)
{
    ULARGE_INTEGER ull;
    ull.LowPart = ft->dwLowDateTime;
    ull.HighPart = ft->dwHighDateTime;
    
    /* Convert from 100-nanosecond intervals since Windows epoch to Unix epoch */
    ull.QuadPart -= 116444736000000000ULL;
    
    /* Convert to seconds */
    *time = ull.QuadPart / 10000000;
}

static int __attribute__((unused)) win_fstatat(int dirfd, const char *pathname, struct stat *buf, int flags)
{
    char full_path[MAX_PATH];
    wchar_t wpath[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA file_attr;
    BY_HANDLE_FILE_INFORMATION file_info;
    HANDLE hFile;
    DWORD win_err;
    BOOL ret;
    
    if (!buf || !pathname) {
        errno = EINVAL;
        return -1;
    }
    
    /* Handle AT_EMPTY_PATH case */
    if ((flags & AT_EMPTY_PATH) && pathname[0] == '\0') {
        if (dirfd == AT_FDCWD) {
            errno = EINVAL;
            return -1;
        }
        
        /* Get file information from the fd itself */
        hFile = (HANDLE)_get_osfhandle(dirfd);
        if (hFile == INVALID_HANDLE_VALUE) {
            errno = EBADF;
            return -1;
        }
        
        if (!GetFileInformationByHandle(hFile, &file_info)) {
            win_err = GetLastError();
            errno = win32_fstatat_convert_errno(win_err);
            return -1;
        }
        
        memset(buf, 0, sizeof(struct stat));
        buf->st_dev = file_info.dwVolumeSerialNumber;
        buf->st_ino = ((uint64_t)file_info.nFileIndexHigh << 32) | file_info.nFileIndexLow;
        buf->st_nlink = file_info.nNumberOfLinks;
        buf->st_size = ((uint64_t)file_info.nFileSizeHigh << 32) | file_info.nFileSizeLow;
        
        /* Set file mode based on attributes */
        buf->st_mode = S_IRUSR | S_IRGRP | S_IROTH;
        if (!(file_info.dwFileAttributes & FILE_ATTRIBUTE_READONLY)) {
            buf->st_mode |= S_IWUSR | S_IWGRP | S_IWOTH;
        }
        if (file_info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            buf->st_mode |= S_IFDIR | S_IXUSR | S_IXGRP | S_IXOTH;
        } else {
            buf->st_mode |= S_IFREG;
        }
        
        /* Convert timestamps - using time_t fields */
        win32_filetime_to_time_t(&file_info.ftCreationTime, &buf->st_ctime);
        win32_filetime_to_time_t(&file_info.ftLastAccessTime, &buf->st_atime);
        win32_filetime_to_time_t(&file_info.ftLastWriteTime, &buf->st_mtime);
        
        return 0;
    }
    
    /* Build full path */
    if (dirfd == AT_FDCWD || pathname[0] == '/' || pathname[0] == '\\' ||
        (strlen(pathname) >= 2 && pathname[1] == ':')) {
        /* Absolute path or AT_FDCWD */
        snprintf(full_path, sizeof(full_path), "%s", pathname);
    } else {
        /* Relative to dirfd - simplified implementation */
        /* In a complete implementation, you would need to get the actual path of dirfd */
        if (dirfd < 0) {
            errno = EBADF;
            return -1;
        }
        snprintf(full_path, sizeof(full_path), "%s", pathname);
    }
    
    /* Handle symbolic links - Windows doesn't support AT_SYMLINK_NOFOLLOW in the same way */
    /* For now, we ignore this flag in this simplified implementation */
    
    /* Convert to wide char */
    if (MultiByteToWideChar(CP_UTF8, 0, full_path, -1, wpath, MAX_PATH) == 0) {
        win_err = GetLastError();
        errno = win32_fstatat_convert_errno(win_err);
        return -1;
    }
    
    /* Get file attributes */
    ret = GetFileAttributesExW(wpath, GetFileExInfoStandard, &file_attr);
    if (!ret) {
        win_err = GetLastError();
        errno = win32_fstatat_convert_errno(win_err);
        return -1;
    }
    
    /* Fill in the stat buffer */
    memset(buf, 0, sizeof(struct stat));
    
    /* Set file mode based on attributes */
    buf->st_mode = S_IRUSR | S_IRGRP | S_IROTH;
    if (!(file_attr.dwFileAttributes & FILE_ATTRIBUTE_READONLY)) {
        buf->st_mode |= S_IWUSR | S_IWGRP | S_IWOTH;
    }
    if (file_attr.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        buf->st_mode |= S_IFDIR | S_IXUSR | S_IXGRP | S_IXOTH;
    } else {
        buf->st_mode |= S_IFREG;
    }
    
    /* File size */
    buf->st_size = ((uint64_t)file_attr.nFileSizeHigh << 32) | file_attr.nFileSizeLow;
    
    /* Convert timestamps - using time_t fields */
    win32_filetime_to_time_t(&file_attr.ftCreationTime, &buf->st_ctime);
    win32_filetime_to_time_t(&file_attr.ftLastAccessTime, &buf->st_atime);
    win32_filetime_to_time_t(&file_attr.ftLastWriteTime, &buf->st_mtime);
    
    /* Set other fields to reasonable defaults */
    buf->st_dev = 0;
    buf->st_ino = 0;
    buf->st_nlink = 1;
    buf->st_uid = 0;
    buf->st_gid = 0;
    buf->st_rdev = 0;
    
    return 0;
}

static int __attribute__((unused)) win_mkdirat(int dirfd, const char *pathname, mode_t mode) {
    // Validate input
    if (!pathname) {
        errno = EINVAL;
        return -1;
    }
    
    // Handle AT_FDCWD case - behave like mkdir()
    if (dirfd == AT_FDCWD) {
        return mkdir(pathname);
    }
    
    // Handle absolute paths - ignore dirfd
    if (pathname[0] == '/' || pathname[0] == '\\' || 
        (strlen(pathname) >= 2 && pathname[1] == ':')) {
        return mkdir(pathname);
    }
    
    // Handle relative path with valid dirfd
    if (dirfd < 0) {
        errno = EBADF;
        return -1;
    }
    
    // Get the path associated with dirfd
    HANDLE hDir = (HANDLE)_get_osfhandle(dirfd);
    if (hDir == INVALID_HANDLE_VALUE) {
        errno = EBADF;
        return -1;
    }
    
    // Get directory path
    char dirPath[PATH_MAX];
    DWORD dirPathLen = GetFinalPathNameByHandleA(hDir, dirPath, PATH_MAX, FILE_NAME_NORMALIZED);
    if (dirPathLen == 0 || dirPathLen >= PATH_MAX) {
        // Fallback for older Windows versions
        errno = EBADF;
        return -1;
    }
    
    // Remove \\?\ prefix if present
    const char *actualDirPath = dirPath;
    if (strncmp(dirPath, "\\\\?\\", 4) == 0) {
        actualDirPath += 4;
    }
    
    // Construct full path
    char fullPath[PATH_MAX];
    size_t dirLen = strlen(actualDirPath);
    size_t pathLen = strlen(pathname);
    
    if (dirLen + pathLen + 2 > PATH_MAX) {
        errno = ENAMETOOLONG;
        return -1;
    }
    
    // Build the path
    strcpy(fullPath, actualDirPath);
    if (dirLen > 0 && actualDirPath[dirLen - 1] != '\\' && actualDirPath[dirLen - 1] != '/') {
        strcat(fullPath, "\\");
    }
    strcat(fullPath, pathname);
    
    // Convert forward slashes to backslashes
    for (char *p = fullPath; *p; p++) {
        if (*p == '/') {
            *p = '\\';
        }
    }
    
    // Create directory using Windows API
    if (CreateDirectoryA(fullPath, NULL)) {
        return 0;
    }
    
    // Handle errors
    DWORD winError = GetLastError();
    switch (winError) {
        case ERROR_ALREADY_EXISTS:
            errno = EEXIST;
            break;
        case ERROR_PATH_NOT_FOUND:
        case ERROR_INVALID_NAME:
            errno = ENOENT;
            break;
        case ERROR_ACCESS_DENIED:
            errno = EACCES;
            break;
        case ERROR_FILENAME_EXCED_RANGE:
            errno = ENAMETOOLONG;
            break;
        case ERROR_FILE_EXISTS:
            errno = EEXIST;
            break;
        default:
            errno = EIO;
            break;
    }
    
    return -1;
}


#define qemu_openat win_openat
#define qemu_renameat win_renameat
#define qemu_unlinkat win_unlinkat
#define qemu_fstatat win_fstatat
#define qemu_mkdirat win_mkdirat

#else
#define qemu_openat openat
#define qemu_renameat   renameat
#define qemu_unlinkat   unlinkat
#define qemu_fstatat    fstatat
#define qemu_mkdirat    mkdirat
#endif

#define qemu_fstat      fstat
#define qemu_utimensat  utimensat

static inline void close_preserve_errno(int fd)
{
    int serrno = errno;
    close(fd);
    errno = serrno;
}

/**
 * close_if_special_file() - Close @fd if neither regular file nor directory.
 *
 * @fd: file descriptor of open file
 * Return: 0 on regular file or directory, -1 otherwise
 *
 * CVE-2023-2861: Prohibit opening any special file directly on host
 * (especially device files), as a compromised client could potentially gain
 * access outside exported tree under certain, unsafe setups. We expect
 * client to handle I/O on special files exclusively on guest side.
 */
static inline int close_if_special_file(int fd)
{
    struct stat stbuf;

    if (qemu_fstat(fd, &stbuf) < 0) {
        close_preserve_errno(fd);
        return -1;
    }
    if (!S_ISREG(stbuf.st_mode) && !S_ISDIR(stbuf.st_mode)) {
        error_report_once(
            "9p: broken or compromised client detected; attempt to open "
            "special file (i.e. neither regular file, nor directory)"
        );
        close(fd);
        errno = ENXIO;
        return -1;
    }

    return 0;
}

static inline int openat_dir(int dirfd, const char *name)
{
    return qemu_openat(dirfd, name,
                       O_DIRECTORY | O_RDONLY | O_NOFOLLOW | O_PATH_9P_UTIL);
}

static inline int openat_file(int dirfd, const char *name, int flags,
                              mode_t mode)
{
    int fd;

#ifndef CONFIG_DARWIN
#ifndef _WIN32
again:
#endif
#endif
    fd = qemu_openat(dirfd, name, flags | O_NOFOLLOW
#ifndef _WIN32
                     | O_NOCTTY | O_NONBLOCK, mode
#else
                     | O_BINARY
#endif
    );
    if (fd == -1) {
#ifndef CONFIG_DARWIN
#ifndef _WIN32
        if (errno == EPERM && (flags & O_NOATIME)) {
            /*
             * The client passed O_NOATIME but we lack permissions to honor it.
             * Rather than failing the open, fall back without O_NOATIME. This
             * doesn't break the semantics on the client side, as the Linux
             * open(2) man page notes that O_NOATIME "may not be effective on
             * all filesystems". In particular, NFS and other network
             * filesystems ignore it entirely.
             */
            flags &= ~O_NOATIME;
            goto again;
        }
#endif
#endif
        return -1;
    }

    /* Only if O_PATH is not set ... */
    if (!(flags & O_PATH_9P_UTIL)) {
        /*
         * Prevent I/O on special files (device files, etc.) on host side,
         * however it is safe and required to allow opening them with O_PATH,
         * as this is limited to (required) path based operations only.
         */
        if (close_if_special_file(fd) < 0) {
            return -1;
        }

#ifndef _WIN32
        int serrno = errno;
        /*
         * O_NONBLOCK was only needed to open the file. Let's drop it. We don't
         * do that with O_PATH since fcntl(F_SETFL) isn't supported, and
         * openat() ignored it anyway.
         */
        int ret;
        ret = fcntl(fd, F_SETFL, flags);
        assert(!ret);
        errno = serrno;
#endif
    }
    return fd;
}

ssize_t fgetxattrat_nofollow(int dirfd, const char *path, const char *name,
                             void *value, size_t size);
int fsetxattrat_nofollow(int dirfd, const char *path, const char *name,
                         void *value, size_t size, int flags);
ssize_t flistxattrat_nofollow(int dirfd, const char *filename,
                              char *list, size_t size);
ssize_t fremovexattrat_nofollow(int dirfd, const char *filename,
                                const char *name);

#ifndef CONFIG_WIN32
/*
 * Darwin has d_seekoff, which appears to function similarly to d_off.
 * However, it does not appear to be supported on all file systems,
 * so ensure it is manually injected earlier and call here when
 * needed.
 */
static inline off_t qemu_dirent_off(struct dirent *dent)
{
#ifdef CONFIG_DARWIN
    return dent->d_seekoff;
#else
    return dent->d_off;
#endif
}
#endif

/**
 * qemu_dirent_dup() - Duplicate directory entry @dent.
 *
 * @dent: original directory entry to be duplicated
 * Return: duplicated directory entry which should be freed with g_free()
 *
 * It is highly recommended to use this function instead of open coding
 * duplication of dirent objects, because the actual struct dirent
 * size may be bigger or shorter than sizeof(struct dirent) and correct
 * handling is platform specific (see gitlab issue #841).
 */
static inline struct dirent *qemu_dirent_dup(struct dirent *dent)
{
    size_t sz = 0;
#if defined _DIRENT_HAVE_D_RECLEN
    /* Avoid use of strlen() if platform supports d_reclen. */
    sz = dent->d_reclen;
#endif
    /*
     * Test sz for zero even if d_reclen is available
     * because some drivers may set d_reclen to zero.
     */
    if (sz == 0) {
        /* Fallback to the most portable way. */
        sz = offsetof(struct dirent, d_name) +
                      strlen(dent->d_name) + 1;
    }
    return g_memdup(dent, sz);
}

/*
 * As long as mknodat is not available on macOS, this workaround
 * using pthread_fchdir_np is needed. qemu_mknodat is defined in
 * os-posix.c. pthread_fchdir_np is weakly linked here as a guard
 * in case it disappears in future macOS versions, because it is
 * is a private API.
 */
#if defined CONFIG_DARWIN && defined CONFIG_PTHREAD_FCHDIR_NP
int pthread_fchdir_np(int fd) __attribute__((weak_import));
#endif
int qemu_mknodat(int dirfd, const char *filename, mode_t mode, dev_t dev);

#endif
