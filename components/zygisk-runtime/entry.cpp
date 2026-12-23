// SPDX-License-Identifier: GPL-3.0-only
#include "runtime.hpp"
#include "pthread_keys.hpp"
#include <fcntl.h>
#include <unistd.h>

extern "C" void duck_pif_module_entry(duck::Table *, JNIEnv *);
extern "C" void duck_pif_companion(int);

namespace {
class Runtime : public zygisk::ModuleBase {
public:
    duck::Table *host = nullptr;
    duck::Engine integrity;
    void initialize(duck::Table *platform, JNIEnv *env) {
        host = platform;
        integrity.initialize(platform, env, duck_pif_module_entry, 0);
    }
    void preAppSpecialize(zygisk::AppSpecializeArgs *args) override {
        // PIF claims its process only when its own config/gates keep its hooks resident.
        integrity.pre(args);
    }
    void postAppSpecialize(const zygisk::AppSpecializeArgs *args) override {
        integrity.post(args);
        release();
    }
    void preServerSpecialize(zygisk::ServerSpecializeArgs *args) override {
        if (integrity.abi) integrity.abi->preServerSpecialize(integrity.abi->impl, args);
    }
    void postServerSpecialize(const zygisk::ServerSpecializeArgs *args) override {
        if (integrity.abi) integrity.abi->postServerSpecialize(integrity.abi->impl, args);
        release();
    }
private:
    void release() {
        if (integrity.unload && host->setOption && duck::pthread_keys_allow_unload())
            host->setOption(host->impl, zygisk::DLCLOSE_MODULE_LIBRARY);
    }
};
}
extern "C" [[gnu::visibility("default")]]
void zygisk_module_entry(duck::Table *table, JNIEnv *env) {
    if (!table || !table->registerModule) return;
    static Runtime runtime;
    static duck::Abi abi(&runtime);
    if (!table->registerModule(table, &abi)) return;
    runtime.initialize(table, env);
}
extern "C" [[gnu::visibility("default")]]
void zygisk_companion_entry(int fd) {
    struct Close { int fd; ~Close() { close(fd); } } owned_client{fd};
    unsigned char identity = 255;
    if (!duck::channel(fd, identity, false)) return;
    duck::keep_pthread_keys();
    if (identity == 0) duck_pif_companion(fd);
}
