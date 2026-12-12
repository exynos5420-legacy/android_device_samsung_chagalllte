/*
 * Copyright (C) 2026 The chagalllte legacy port
 * SPDX-License-Identifier: Apache-2.0
 *
 * Pre-M platform shims for the universal5420 fingerprint HAL (GB/ICS
 * bionic, gcc 4.4). Force-included by Android.mk.
 */
#ifndef FP_COMPAT_H_
#define FP_COMPAT_H_

#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1 /* pipe2() */
#endif
#include <fcntl.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/endian.h>

/* gcc 4.4 predates C11 _Static_assert. */
#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 201112L
#define FP_CONCAT_(a, b) a##b
#define FP_CONCAT(a, b) FP_CONCAT_(a, b)
#define _Static_assert(cond, msg) \
    typedef char FP_CONCAT(fp_static_assert_, __LINE__)[(cond) ? 1 : -1]
#endif

#ifndef O_CLOEXEC
#define O_CLOEXEC 02000000
#endif

/* Old bionic only declares the BSD byte-order helpers as functions. */
#undef htobe32
#undef htobe64
#define htobe32(x) __swap32(x)
#define htobe64(x) __swap64(x)

/* No arc4random_buf before JB bionic: fill from the kernel RNG. */
static inline void fp_random_buf(void *buf, size_t len) {
    uint8_t *p = (uint8_t *)buf;
    int fd = open("/dev/urandom", O_RDONLY);
    size_t done = 0;
    if (fd >= 0) {
        while (done < len) {
            ssize_t n = read(fd, p + done, len - done);
            if (n <= 0)
                break;
            done += (size_t)n;
        }
        close(fd);
    }
    /* Fallback; the challenge only needs to be unpredictable enough. */
    while (done < len)
        p[done++] = (uint8_t)arc4random();
}
#define arc4random_buf(buf, len) fp_random_buf((buf), (len))

#endif /* FP_COMPAT_H_ */
