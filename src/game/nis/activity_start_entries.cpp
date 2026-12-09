#include "game/nis/nisactivity.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::nis {
struct NISActivityStartEntries {
    static void Start(void* face, volatile unsigned* arguments) {
        auto* const object = reinterpret_cast<NISActivity*>(reinterpret_cast<unsigned>(face) - 0x48u);
        using TrackWord = int __attribute__((may_alias));
        const char* const name = reinterpret_cast<const char*>(arguments[1]);
        object->StartArguments(arguments[0], name, *reinterpret_cast<volatile TrackWord*>(&arguments[2]), arguments[3]);
    }
};
__attribute__((naked)) void NFS_THISCALL NISActivity_Start(void*, int, const char*, int, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $16"
                 :: "i"(&NISActivityStartEntries::Start));
}
}  // namespace nfs::nis
NFS_BIND_CODE(0x006f51f0, nfs::nis::NISActivity_Start);
NFS_DIAGNOSTIC_CODE(0x006f51f0, nfs::nis::NISActivity_Start);
