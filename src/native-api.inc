// SPDX-License-Identifier: MIT
// Streamline SDK. Request DLSS SR in DLAA mode only. ReShade and the existing
// consumer discover native DLSS calls on their own. No Feeder or sl.dlss_nr.
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>
#include <iostream>
#include "sl.h"
#include "sl_dlss.h"
static void slSink(sl::LogType type, const char *txt) {
    if (out && txt && type != sl::LogType::eInfo) {
        fprintf(out, "SL %s\n", txt);
        fflush(out);
    }
}
#define R2_SL(fn)                                                                                  \
    auto fn = (PFun_##fn *)GetProcAddress(slModule, #fn);                                          \
    if (!fn) {                                                                                     \
        fprintf(out, "Missing " #fn "\n");                                                         \
        return 23;                                                                                 \
    }
static void checkSL(sl::Result x, const char *action) {
    if (x != sl::Result::eOk) {
        fprintf(out, "SL failure %s %d\n", action, int(x));
        fflush(out);
        throw std::runtime_error("SR");
    }
}
#define SL_PASS(x) checkSL((x), #x)
