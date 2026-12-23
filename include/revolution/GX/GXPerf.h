#ifndef RVL_SDK_GX_PERF_H
#define RVL_SDK_GX_PERF_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// The metric names are not known. They are numbered by value.
typedef enum _GXPerf0 {
    GX_PERF0_0,
    GX_PERF0_1,
    GX_PERF0_2,
    GX_PERF0_3,
    GX_PERF0_4,
    GX_PERF0_5,
    GX_PERF0_6,
    GX_PERF0_7,
    GX_PERF0_8,
    GX_PERF0_9,
    GX_PERF0_10,
    GX_PERF0_11,
    GX_PERF0_12,
    GX_PERF0_13,
    GX_PERF0_14,
    GX_PERF0_15,
    GX_PERF0_16,
    GX_PERF0_17,
    GX_PERF0_18,
    GX_PERF0_19,
    GX_PERF0_20,
    GX_PERF0_21,
    GX_PERF0_22,
    GX_PERF0_23,
    GX_PERF0_24,
    GX_PERF0_25,
    GX_PERF0_26,
    GX_PERF0_27,
    GX_PERF0_28,
    GX_PERF0_29,
    GX_PERF0_30,
    GX_PERF0_31,
    GX_PERF0_32,
    GX_PERF0_33,
    GX_PERF0_34,
    GX_PERF0_35, // No counter
} GXPerf0;

typedef enum _GXPerf1 {
    GX_PERF1_0,
    GX_PERF1_1,
    GX_PERF1_2,
    GX_PERF1_3,
    GX_PERF1_4,
    GX_PERF1_5,
    GX_PERF1_6,
    GX_PERF1_7,
    GX_PERF1_8,
    GX_PERF1_9,
    GX_PERF1_10,
    GX_PERF1_11,
    GX_PERF1_12,
    GX_PERF1_13,
    GX_PERF1_14,
    GX_PERF1_15,
    GX_PERF1_16,
    GX_PERF1_17,
    GX_PERF1_18,
    GX_PERF1_19,
    GX_PERF1_20,
    GX_PERF1_21,
    GX_PERF1_22, // No counter
} GXPerf1;

void GXSetGPMetric(GXPerf0 perf0, GXPerf1 perf1);
void GXClearGPMetric(void);

#ifdef __cplusplus
}
#endif
#endif
