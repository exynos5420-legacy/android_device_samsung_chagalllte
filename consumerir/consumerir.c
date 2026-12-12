/*
 * Copyright (C) 2013 The Android Open Source Project
 * Copyright (C) 2014 The CyanogenMod Project
 * Copyright (C) 2026 The chagalllte legacy port
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Consumer IR HAL for the Galaxy Tab S IR blaster: a Lattice iCE40 FPGA
 * (kernel ice4_fpga, bitstream in the kernel) that the kernel feeds over
 * I2C. The kernel takes "carrier,cycles,cycles,..." in sysfs: each on/off
 * duration counted in carrier periods, 16 bits each. The write returns once
 * the pattern was emitted; ir_send_result then says whether the FPGA acked.
 */

#define LOG_TAG "ConsumerIrHal"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <cutils/log.h>
#include <hardware/hardware.h>
#include <hardware/consumerir.h>

#include "ril_log_compat.h"

#define IR_SEND "/sys/class/sec/sec_ir/ir_send"
#define IR_SEND_RESULT "/sys/class/sec/sec_ir/ir_send_result"

/* The kernel parses one sysfs page; its I2C buffer holds 1021 durations. */
#define MAX_TEXT 4096
#define MAX_DURATIONS 1000

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/* The FPGA generates any carrier; these are the ones stock offers. */
static const consumerir_freq_range_t consumerir_freqs[] = {
    { .min = 30000, .max = 30000 },
    { .min = 33000, .max = 33000 },
    { .min = 36000, .max = 36000 },
    { .min = 38000, .max = 38000 },
    { .min = 40000, .max = 40000 },
    { .min = 56000, .max = 56000 },
};

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static int write_all(int fd, const char *buf, size_t len) {
    while (len > 0) {
        ssize_t n = write(fd, buf, len);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -errno;
        }
        buf += n;
        len -= (size_t)n;
    }
    return 0;
}

static int read_result(void) {
    char c = 0;
    int fd = open(IR_SEND_RESULT, O_RDONLY);
    if (fd < 0)
        return -errno;
    if (read(fd, &c, 1) != 1)
        c = 0;
    close(fd);
    return c == '1' ? 0 : -EIO;
}

static int consumerir_transmit(struct consumerir_device *dev __attribute__((unused)),
        int carrier_freq, const int pattern[], int pattern_len) {
    char *text;
    int len, i, ret, fd;

    if (carrier_freq <= 0 || pattern_len <= 0 || pattern == NULL)
        return -EINVAL;
    if (pattern_len > MAX_DURATIONS) {
        ALOGE("Pattern too long: %d durations (max %d)", pattern_len, MAX_DURATIONS);
        return -EINVAL;
    }

    text = malloc(MAX_TEXT);
    if (text == NULL)
        return -ENOMEM;

    len = snprintf(text, MAX_TEXT, "%d", carrier_freq);
    for (i = 0; i < pattern_len && len < MAX_TEXT; i++) {
        /* microseconds -> carrier periods, rounded; 0 would end the list */
        long long cycles = ((long long)pattern[i] * carrier_freq + 500000) / 1000000;
        if (cycles < 1)
            cycles = 1;
        if (cycles > 0xffff)
            cycles = 0xffff;
        len += snprintf(text + len, MAX_TEXT - len, ",%d", (int)cycles);
    }
    if (len >= MAX_TEXT) {
        ALOGE("Pattern does not fit one sysfs write");
        free(text);
        return -EINVAL;
    }

    pthread_mutex_lock(&g_lock);
    fd = open(IR_SEND, O_WRONLY);
    if (fd < 0) {
        ret = -errno;
        ALOGE("Cannot open " IR_SEND ": %s", strerror(errno));
    } else {
        /* Blocks while the FPGA emits the pattern. */
        ret = write_all(fd, text, (size_t)len);
        close(fd);
        if (ret == 0)
            ret = read_result();
        if (ret)
            ALOGE("IR transmit failed: %d", ret);
    }
    pthread_mutex_unlock(&g_lock);

    free(text);
    return ret;
}

static int consumerir_get_num_carrier_freqs(struct consumerir_device *dev __attribute__((unused))) {
    return ARRAY_SIZE(consumerir_freqs);
}

static int consumerir_get_carrier_freqs(struct consumerir_device *dev __attribute__((unused)),
        size_t len, consumerir_freq_range_t *ranges) {
    size_t to_copy = ARRAY_SIZE(consumerir_freqs);

    if (len < to_copy)
        to_copy = len;
    memcpy(ranges, consumerir_freqs, to_copy * sizeof(consumerir_freq_range_t));
    return to_copy;
}

static int consumerir_close(hw_device_t *dev) {
    free(dev);
    return 0;
}

static int consumerir_open(const hw_module_t *module, const char *name,
        hw_device_t **device) {
    consumerir_device_t *dev;

    if (name == NULL || strcmp(name, CONSUMERIR_TRANSMITTER) != 0)
        return -EINVAL;
    if (device == NULL) {
        ALOGE("NULL device on open");
        return -EINVAL;
    }
    if (access(IR_SEND, W_OK) != 0) {
        ALOGE("No IR blaster (" IR_SEND "): %s", strerror(errno));
        return -ENODEV;
    }

    dev = calloc(1, sizeof(consumerir_device_t));
    if (dev == NULL)
        return -ENOMEM;

    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.version = 0;
    dev->common.module = (struct hw_module_t *)module;
    dev->common.close = consumerir_close;
    dev->transmit = consumerir_transmit;
    dev->get_num_carrier_freqs = consumerir_get_num_carrier_freqs;
    dev->get_carrier_freqs = consumerir_get_carrier_freqs;

    *device = (hw_device_t *)dev;
    return 0;
}

static struct hw_module_methods_t consumerir_module_methods = {
    .open = consumerir_open,
};

consumerir_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag           = HARDWARE_MODULE_TAG,
#ifdef HAL_MODULE_HAS_API_VERSIONS
        .module_api_version = CONSUMERIR_MODULE_API_VERSION_1_0,
        .hal_api_version    = HARDWARE_HAL_API_VERSION,
#else
        /* pre-JB hw_module_t: same slots, older names */
        .version_major = CONSUMERIR_MODULE_API_VERSION_1_0,
        .version_minor = HARDWARE_HAL_API_VERSION,
#endif
        .id            = CONSUMERIR_HARDWARE_MODULE_ID,
        .name          = "Universal5420 iCE40 Consumer IR HAL",
        .author        = "The CyanogenMod Project",
        .methods       = &consumerir_module_methods,
    },
};
