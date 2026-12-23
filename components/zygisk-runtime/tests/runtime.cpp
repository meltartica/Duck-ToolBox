// SPDX-License-Identifier: GPL-3.0-only
#include "runtime.hpp"
#include "pthread_keys.hpp"
#include <cassert>
#include <chrono>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {
duck::Abi *registered = nullptr;
unsigned unloads = 0, forces = 0;
unsigned keeps_keys = 0;
bool pif_keeps = false;
bool persistent_keys = false;
int socket_fd = -1;
bool register_root(duck::Table *, duck::Abi *abi) { registered = abi; return abi->api_version == 4; }
void host_option(void *, zygisk::Option option) {
    if (option == zygisk::DLCLOSE_MODULE_LIBRARY) ++unloads;
    else if (option == zygisk::FORCE_DENYLIST_UNMOUNT) ++forces;
}
int host_connect(void *) { return socket_fd; }
int host_directory(void *) { return 37; }
uint32_t host_flags(void *) { return 19; }
class Probe : public zygisk::ModuleBase {
public:
    duck::Table *table = nullptr;
    void preAppSpecialize(zygisk::AppSpecializeArgs *) override {
        table->setOption(table->impl, zygisk::FORCE_DENYLIST_UNMOUNT);
        if (!pif_keeps) table->setOption(table->impl, zygisk::DLCLOSE_MODULE_LIBRARY);
    }
    void preServerSpecialize(zygisk::ServerSpecializeArgs *) override {
        table->setOption(table->impl, zygisk::DLCLOSE_MODULE_LIBRARY);
    }
};
Probe pif_probe;
duck::Abi pif_abi(&pif_probe);
void specialize(bool keep_pif) {
    pif_keeps = keep_pif;
    unloads = forces = keeps_keys = 0;
    duck::Table host{};
    host.registerModule = register_root;
    host.setOption = host_option;
    host.connectCompanion = host_connect;
    host.getModuleDir = host_directory;
    host.getFlags = host_flags;
    zygisk_module_entry(&host, nullptr);
    assert(registered);
    registered->preAppSpecialize(registered->impl, nullptr);
    assert(unloads == 0); // A child cannot unload the shared ELF from inside a callback.
    registered->postAppSpecialize(registered->impl, nullptr);
    assert(unloads == (keep_pif ? 0u : 1u));
    assert(pif_probe.table->getModuleDir(pif_probe.table->impl) == 37);
    registered->preServerSpecialize(registered->impl, nullptr);
    unsigned before = unloads;
    registered->postServerSpecialize(registered->impl, nullptr);
    assert(unloads == before + 1);
}
}
void duck::keep_pthread_keys() { ++keeps_keys; persistent_keys = true; }
bool duck::pthread_keys_allow_unload() { return !persistent_keys; }
extern "C" void duck_pif_module_entry(duck::Table *table, JNIEnv *) {
    pif_probe.table = table;
    assert(table->registerModule(table, &pif_abi));
}
extern "C" void duck_pif_companion(int fd) { assert(write(fd, "P", 1) == 1); }
int main() {
    static_assert(ZYGISK_API_VERSION == 4);
    static_assert(sizeof(duck::Table) == 10 * sizeof(void *));
    for (bool pif : {false, true}) specialize(pif);
    persistent_keys = true;
    duck::Table host{};
    host.registerModule = register_root;
    host.setOption = host_option;
    zygisk_module_entry(&host, nullptr);
    registered->preServerSpecialize(registered->impl, nullptr);
    auto before = unloads;
    registered->postServerSpecialize(registered->impl, nullptr);
    assert(unloads == before);
    for (unsigned char identity : {0, 1, 2}) {
        int pair[2]; assert(socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0);
        assert(duck::channel(pair[0], identity, true));
        auto keeps_before = keeps_keys;
        zygisk_companion_entry(pair[1]);
        assert(keeps_keys == keeps_before + 1);
        if (identity == 0) {
            char response = 0; assert(read(pair[0], &response, 1) == 1);
            assert(response == 'P');
        }
        assert(fcntl(pair[1], F_GETFD) < 0); // Root entry closes the incoming descriptor once.
        close(pair[0]);
    }
    int pair[2]; assert(socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0);
    auto start = std::chrono::steady_clock::now(); unsigned char identity = 0;
    assert(!duck::channel(pair[0], identity, false));
    assert(std::chrono::steady_clock::now() - start < std::chrono::seconds(2));
    close(pair[0]); close(pair[1]);
}
