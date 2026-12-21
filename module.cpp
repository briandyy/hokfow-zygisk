#include <jni.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>
#include <android/log.h>
#include "zygisk.hpp"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "HOKFOW", __VA_ARGS__)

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

static bool patch(void* base, uintptr_t off, const uint8_t* code, size_t len) {
    void* page = (void*)((uintptr_t)base + off);
    uintptr_t ps = (uintptr_t)page & ~(uintptr_t)(getpagesize() - 1);
    if (mprotect((void*)ps, getpagesize(), PROT_READ | PROT_WRITE | PROT_EXEC) != 0) return false;
    memcpy(page, code, len);
    __builtin___clear_cache((char*)page, (char*)page + len);
    return true;
}

class FowModule : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api* api, JNIEnv* env) override { this->api = api; }
    void postAppSpecialize(const zygisk::AppSpecializeArgs* args) override {
        void* base = find_base("libGameCore.so");
        if (!base) { LOG("libGameCore not found"); return; }
        LOG("libGameCore base=%p", base);
        // mov w0,#1 ; ret
        const uint8_t code[8] = {0x20,0x00,0x80,0x52,0xC0,0x03,0x5F,0xD6};
        bool a = patch(base, 0x2fc7280, code, 8);
        bool b = patch(base, 0x2fc7f2c, code, 8);
        LOG("patch visible=%d range=%d", a, b);
    }
private:
    zygisk::Api* api = nullptr;
};

REGISTER_ZYGISK_MODULE(FowModule)
