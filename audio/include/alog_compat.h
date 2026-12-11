/* JB-style ALOG* names on GB's cutils/log.h */
#ifndef CHAGALLLTE_ALOG_COMPAT_H
#define CHAGALLLTE_ALOG_COMPAT_H
#include <cutils/log.h>
#ifndef ALOGV
#define ALOGV LOGV
#define ALOGD LOGD
#define ALOGI LOGI
#define ALOGW LOGW
#define ALOGE LOGE
#define ALOGV_IF LOGV_IF
#define ALOGD_IF LOGD_IF
#define ALOGI_IF LOGI_IF
#define ALOGW_IF LOGW_IF
#define ALOGE_IF LOGE_IF
#endif
#endif
