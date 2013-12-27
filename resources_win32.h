#ifndef __resources_win32_h__
#define __resources_win32_h__

#ifndef __DEG_HDS__
//#define __DEG_HDS__
#endif

#include <errno.h>
#include <windows.h>

#ifndef uid_t
#define uid_t int32_t
#endif

#ifndef gid_t
#define gid_t int32_t
#endif

#ifndef UTIME_NOW
#define UTIME_NOW       ((1l << 30) - 1l)
#endif
#ifndef UTIME_OMIT
#define UTIME_OMIT      ((1l << 30) - 2l)
#endif

struct timespec {
    time_t  tv_sec;     /* seconds */
    long    tv_nsec;    /* nanoseconds */
};

typedef struct {
    WORD val[2];
} fsid_t;

struct statfs {
   DWORD  f_type;
   DWORD  f_bsize;
   DWORD  f_blocks;
   DWORD  f_bfree;
   DWORD  f_bavail;
   DWORD  f_files;
   DWORD  f_ffree;
   fsid_t f_fsid;
   DWORD  f_namelen;
   DWORD  f_spare[6];
};

#define O_NOCTTY           0400
#define O_NONBLOCK        04000
#define O_DSYNC          010000 /* Synchronize data.  */
#define O_DIRECTORY     0200000 /* Must be a directory.  */
#define O_NOFOLLOW      0400000 /* Do not follow links.  */
#define O_DIRECT         040000 /* Direct disk access.  */
#define O_NOATIME      01000000 /* Do not set atime.  */
#define O_SYNC         04010000
#define O_ASYNC          020000
#define O_FSYNC          O_SYNC
#define FASYNC          O_ASYNC

#ifndef EOPNOTSUPP
#define EOPNOTSUPP ENOSYS
#endif

#ifndef ENOBUFS
#define ENOBUFS EFAULT
#endif

#endif
