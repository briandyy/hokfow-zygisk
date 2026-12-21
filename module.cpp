#include <jni.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <android/log.h>
#include "zygisk.hpp"
#include "dobby.h"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "HOKFOW", __VA_ARGS__)

static void (*orig_notify)(void*, void*, int) = nullptr;
static void my_notify(void* self, void* obj, int flag) {
    uint32_t id = 0;
    if (obj) { void* vt = *(void**)obj; if (vt) id = *(uint32_t*)((char*)vt + 92); }
    LOG("FowNotify id=%u flag=%d", id, flag);
    orig_notify(self, obj, flag);
}

static int (*orig_isvis)(void*, int) = nullptr;
static int my_isvis(void* self, int idx) {
    int r = orig_isvis(self, idx);
    LOG("FowIsVis idx=%d -> %d", idx, r);
    return r;
}

static void* find_base(const char* name) {
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return nullptr;
    char line[512]; void* base = nullptr;
    while (fgets(line, sizeof line, f)) {
        if (strstr(line, name)) { base = (void*)strtoull(line, nullptr, 16); break; }
    }
    fclose(f);
    return base;
}

class FowModule : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api* api, JNIEnv* env) override { this->api = api; }
    void postAppSpecialize(const zygisk::AppSpecializeArgs* args) override {
        void* base = find_base("libGameCore.so");
        if (!base) { LOG("libGameCore not found"); return; }
        LOG("libGameCore base=%p", base);
        DobbyHook((void*)((char*)base + 0x2fc7790), (void*)my_notify, (void**)&orig_notify);
        DobbyHook((void*)((char*)base + 0x2fc7280), (void*)my_isvis, (void**)&orig_isvis);
        LOG("hooks installed");
    }
private:
    zygisk::Api* api = nullptr;
};

REGISTER_ZYGISK_MODULE(FowModule)
