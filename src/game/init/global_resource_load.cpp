#include "game/init/global_resource_load.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/file/archives/resource_file.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
void* Create_65fd30(const char* name, unsigned kind, unsigned flags,
                    unsigned offset, unsigned size);
unsigned NFS_THISCALL BeginLoad_6616f0(void* file, unsigned callback, unsigned context);
unsigned THREAD_yield(unsigned milliseconds);
}

namespace nfs::init {

unsigned GlobalResourceLoad::LoadStartupBundle() {
    RequestBundle();
    return WaitForIdle();
}

// The five Create words are retired before the two BeginLoad words. There
// is no null guard in the original startup path and no completion callback.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
GlobalResourceLoad::RequestBundle() {
    const volatile unsigned frameAnchor = 0;
    asm volatile(
        "lea %[frame], %%eax\n\t"
        "pushl $0\n\tpushl $0\n\tpushl $0\n\tpushl $1\n\tpushl %[file]\n\t"
        "call %P[create]\n\taddl $20, %%esp\n\t"
        "pushl $0\n\tpushl $0\n\tmovl %%eax, %%ecx\n\tcall %P[begin]"
        :
        : [frame] "m"(frameAnchor), [file] "i"(NFS_AT(rdata_008A8F60)),
          [create] "i"(&file::Create_65fd30), [begin] "i"(&file::BeginLoad_6616f0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

unsigned GlobalResourceLoad::WaitForIdle() {
    for (;;) {
        file::ResourceLoading::Service();
        // The second counter is read only after the first one is zero. Both
        // are fresh loads after Service, including on every loop iteration.
        const unsigned first =
            *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00925858));
        if (first == 0) {
            const unsigned second =
                *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0092585C));
            if (second == 0) {
                // The native exit leaves the final zero counter in full EAX.
                return second;
            }
        }
        YieldOnce();
    }
}

// Retire the timeout before returning to the next zero-argument Service call.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
GlobalResourceLoad::YieldOnce() {
    const volatile unsigned frameAnchor = 0;
    asm volatile(
        "lea %[frame], %%eax\n\tpushl $8\n\t"
        "call %P[yield]\n\taddl $4, %%esp"
        :
        : [frame] "m"(frameAnchor), [yield] "i"(&file::THREAD_yield)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00662b30, nfs::init::GlobalResourceLoad::LoadStartupBundle);
NFS_DIAGNOSTIC_CODE(0x00662b30, nfs::init::GlobalResourceLoad::LoadStartupBundle);
