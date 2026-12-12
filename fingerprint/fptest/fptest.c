/*
 * Copyright (C) 2026 The chagalllte legacy port
 * SPDX-License-Identifier: Apache-2.0
 *
 * fptest: drive the fingerprint HAL from the shell (no framework).
 *   fptest list | enroll | auth | remove <fid|0>
 * Must run as system (the HAL database lives in /data/system/fingerprint).
 */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <hardware/hardware.h>
#include <hardware/fingerprint.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static int done;
static int result;

static void finish(int r) {
    pthread_mutex_lock(&lock);
    done = 1;
    result = r;
    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&lock);
}

static void notify(const fingerprint_msg_t *msg) {
    switch (msg->type) {
    case FINGERPRINT_ERROR:
        printf("error %d\n", msg->data.error);
        if (msg->data.error != FINGERPRINT_ERROR_CANCELED)
            finish(-msg->data.error);
        break;
    case FINGERPRINT_ACQUIRED:
        printf("acquired %d\n", msg->data.acquired.acquired_info);
        break;
    case FINGERPRINT_TEMPLATE_ENROLLING:
        printf("enrolling fid=%u remaining=%u\n", msg->data.enroll.finger.fid,
               msg->data.enroll.samples_remaining);
        if (msg->data.enroll.samples_remaining == 0)
            finish(0);
        break;
    case FINGERPRINT_TEMPLATE_REMOVED:
        printf("removed fid=%u remaining=%u\n", msg->data.removed.finger.fid,
               msg->data.removed.remaining_templates);
        if (msg->data.removed.remaining_templates == 0)
            finish(0);
        break;
    case FINGERPRINT_AUTHENTICATED:
        if (msg->data.authenticated.finger.fid) {
            printf("authenticated fid=%u\n", msg->data.authenticated.finger.fid);
            finish(0);
        } else {
            printf("rejected\n");
        }
        break;
    case FINGERPRINT_TEMPLATE_ENUMERATING:
        printf("enrolled fid=%u remaining=%u\n", msg->data.enumerated.finger.fid,
               msg->data.enumerated.remaining_templates);
        if (msg->data.enumerated.remaining_templates == 0)
            finish(0);
        break;
    default:
        printf("msg type %d\n", msg->type);
    }
    fflush(stdout);
}

static int wait_done(int secs) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += secs;
    pthread_mutex_lock(&lock);
    while (!done) {
        if (pthread_cond_timedwait(&cond, &lock, &ts) == ETIMEDOUT) {
            pthread_mutex_unlock(&lock);
            printf("timeout\n");
            return -ETIMEDOUT;
        }
    }
    pthread_mutex_unlock(&lock);
    return result;
}

int main(int argc, char **argv) {
    const hw_module_t *module;
    fingerprint_device_t *dev;
    int ret;

    if (argc < 2) {
        fprintf(stderr, "usage: %s list|enroll|auth|remove <fid>\n", argv[0]);
        return 1;
    }
    ret = hw_get_module(FINGERPRINT_HARDWARE_MODULE_ID, &module);
    if (ret) {
        fprintf(stderr, "hw_get_module: %d\n", ret);
        return 1;
    }
    printf("module %s api 0x%x\n", module->name, module->version_major);
    ret = module->methods->open(module, NULL, (hw_device_t **)&dev);
    if (ret) {
        fprintf(stderr, "open: %d\n", ret);
        return 1;
    }
    dev->set_notify(dev, notify);
    dev->set_active_group(dev, 0, "/data/system/fingerprint");

    if (!strcmp(argv[1], "list")) {
        dev->enumerate(dev);
        ret = wait_done(5);
    } else if (!strcmp(argv[1], "enroll")) {
        hw_auth_token_t hat;
        memset(&hat, 0, sizeof(hat));
        hat.version = HW_AUTH_TOKEN_VERSION;
        hat.challenge = dev->pre_enroll(dev);
        hat.user_id = 1;
        hat.authenticator_type = htonl(HW_AUTH_PASSWORD);
        printf("swipe your finger repeatedly\n");
        ret = dev->enroll(dev, &hat, 0, 60);
        if (!ret)
            ret = wait_done(90);
        dev->post_enroll(dev);
    } else if (!strcmp(argv[1], "auth")) {
        printf("swipe your finger\n");
        ret = dev->authenticate(dev, 0, 0);
        if (!ret)
            ret = wait_done(30);
        dev->cancel(dev);
    } else if (!strcmp(argv[1], "remove") && argc > 2) {
        ret = dev->remove(dev, 0, atoi(argv[2]));
        if (!ret)
            ret = wait_done(10);
    } else {
        fprintf(stderr, "unknown command\n");
        ret = 1;
    }
    dev->common.close(&dev->common);
    printf("result %d\n", ret);
    return ret ? 1 : 0;
}
