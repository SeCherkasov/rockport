#include <asm/ldt.h>
#include <cstddef>
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace nfs::platform {
namespace {

// The retained x86 game exception ABI uses FS; host glibc owns GS.
struct alignas(16) ThreadEnvironmentBlock {
    unsigned exceptionChain;
    unsigned stackBase;
    unsigned stackLimit;
    unsigned unk_0c[3];
    ThreadEnvironmentBlock* self;
    unsigned unk_1c;
    unsigned processId;
    unsigned threadId;
    unsigned reserved[1014];
};
static_assert(sizeof(ThreadEnvironmentBlock) == 4096);
static_assert(offsetof(ThreadEnvironmentBlock, self) == 0x18);
static_assert(offsetof(ThreadEnvironmentBlock, processId) == 0x20);
static_assert(offsetof(ThreadEnvironmentBlock, threadId) == 0x24);

class ThreadEnvironment final {
public:
    static void Initialize();

private:
    static void ReadStackBounds();
    static unsigned InheritedEntry();
    static void InstallSegment();
    static thread_local bool initialized_;
    static thread_local ThreadEnvironmentBlock block_;
};

thread_local bool ThreadEnvironment::initialized_ = false;
thread_local ThreadEnvironmentBlock ThreadEnvironment::block_{};

void ThreadEnvironment::ReadStackBounds() {
    pthread_attr_t attributes;
    if (pthread_getattr_np(pthread_self(), &attributes) != 0) return;
    void* base = nullptr;
    size_t bytes = 0;
    if (pthread_attr_getstack(&attributes, &base, &bytes) == 0) {
        block_.stackBase = reinterpret_cast<unsigned>(base) + bytes;
        block_.stackLimit = reinterpret_cast<unsigned>(base);
    }
    pthread_attr_destroy(&attributes);
}

unsigned ThreadEnvironment::InheritedEntry() {
    unsigned short inheritedFs = 0;
    unsigned short hostGs = 0;
    asm volatile("movw %%fs,%0; movw %%gs,%1"
                 : "=r"(inheritedFs), "=r"(hostGs));
    if ((inheritedFs & 7u) == 3u && (inheritedFs >> 3) != 0 &&
        ((hostGs & 4u) != 0 || (inheritedFs >> 3) != (hostGs >> 3))) {
        user_desc inherited{};
        inherited.entry_number = inheritedFs >> 3;
        if (syscall(SYS_get_thread_area, &inherited) == 0 &&
            inherited.limit == sizeof(block_) - 1 && inherited.seg_32bit &&
            !inherited.contents && !inherited.read_exec_only &&
            !inherited.limit_in_pages && !inherited.seg_not_present &&
            inherited.useable) {
            return inherited.entry_number;
        }
    }
    return ~0u;
}

void ThreadEnvironment::InstallSegment() {
    user_desc descriptor{};
    // Workers inherit FS. Reuse its compatible GDT entry rather than spending
    // another TLS slot at each nested generation of workers.
    descriptor.entry_number = InheritedEntry();
    descriptor.base_addr = reinterpret_cast<unsigned>(&block_);
    descriptor.limit = sizeof(block_) - 1;
    descriptor.seg_32bit = 1;
    descriptor.useable = 1;
    if (syscall(SYS_set_thread_area, &descriptor) != 0) _exit(126);
    const unsigned short selector = (descriptor.entry_number << 3) | 3;
    asm volatile("movw %0,%%fs" : : "rm"(selector));
}

void ThreadEnvironment::Initialize() {
    if (initialized_) return;
    block_.exceptionChain = ~0u;
    block_.self = &block_;
    block_.processId = getpid();
    block_.threadId = syscall(SYS_gettid);
    ReadStackBounds();
    InstallSegment();
    initialized_ = true;
}

}  // namespace
}  // namespace nfs::platform

extern "C" void nfs_linux_initialize_thread() {
    nfs::platform::ThreadEnvironment::Initialize();
}
