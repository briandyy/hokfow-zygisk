#include <jni.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <thread>
#include <chrono>
#include <sys/mman.h>
#include <unistd.h>
#include <android/log.h>
#include "zygisk.hpp"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "HOKFOW", __VA_ARGS__)
#define PKG "com.levelinfinite.sgameGlobal"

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

static void worker() {
    for (int i = 0; i < 240; i++) {
        void* base = find_base("libGameCore.so");
        if (base) {
            LOG("libGameCore base=%p (try %d)", base, i);
            const uint8_t code[8] = {0x20,0x00,0x80,0x52,0xC0,0x03,0x5F,0xD6};
            bool a = patch(base, 0x2fc7280, code, 8);
            bool b = patch(base, 0x2fc7f2c, code, 8);
            LOG("patch visible=%d range=%d", a, b);
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    LOG("libGameCore not found after timeout");
}

class FowModule : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api* api, JNIEnv* env) override {
        this->api = api;
        this->env = env;
    }
    void postAppSpecialize(const zygisk::AppSpecializeArgs* args) override {
        if (!args || !args->nice_name) return;
        const char* name = env->GetStringUTFChars(args->nice_name, nullptr);
        if (!name) return;
        bool isTarget = strcmp(name, PKG) == 0;
        if (isTarget) LOG("target process: %s", name);
        env->ReleaseStringUTFChars(args->nice_name, name);
        if (!isTarget) return;
        std::thread(worker).detach();
    }
private:
    zygisk::Api* api = nullptr;
    JNIEnv* env = nullptr;
};

REGISTER_ZYGISK_MODULE(FowModule)
