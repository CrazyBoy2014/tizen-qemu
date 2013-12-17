#ifndef __resources_win32_h__
#define __resources_win32_h__

#include <errno.h>

#ifndef uid_t
#define uid_t int32_t
#endif

#ifndef gid_t
#define gid_t int32_t
#endif
#if 1
struct timespec {
    time_t  tv_sec;     /* seconds */
    long    tv_nsec;    /* nanoseconds */
};
#endif
typedef struct {
    int     val[2];
} fsid_t;

struct statfs {
   long    f_type;     /* 파일 시스템 타입(아래에서 보여준다) */
   long    f_bsize;    /* 최적화된 전송 블럭 크기 */
   long    f_blocks;   /* 파일 시스템내 총 데이터 블럭들 */
   long    f_bfree;    /* 파일 시스템내 여유 블럭들 */
   long    f_bavail;   /* 비-슈퍼 유저를 위한 여유 블럭들 */
   long    f_files;    /* 파일 시스템내 총 파일 노드들 */
   long    f_ffree;    /* 파일 시스템내 여유 파일 노드들 */
   fsid_t  f_fsid;     /* 파일 시스템 ID */
   long    f_namelen;  /* 파일 이름의 최대 길이 */
   long    f_spare[6]; /* 나중을 위한 여유분 */
};

#define O_NOCTTY           0400
#define O_NONBLOCK        04000
#define O_DSYNC          010000 /* Synchronize data.  */
#define O_DIRECTORY     0200000 /* Must be a directory.  */
#define O_NOFOLLOW      0400000 /* Do not follow links.  */
#define O_DIRECT         040000 /* Direct disk access.  */
#define O_NOATIME      01000000 /* Do not set atime.  */
#define O_SYNC         04010000
#define O_FSYNC          O_SYNC
#define O_ASYNC          020000
#define FASYNC          O_ASYNC

#ifndef EOPNOTSUPP
#define EOPNOTSUPP ENOSYS
#endif

#ifndef ENOBUFS
#define ENOBUFS EFAULT
#endif

#endif
