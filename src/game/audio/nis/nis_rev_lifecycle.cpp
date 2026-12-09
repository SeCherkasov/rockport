#include "game/audio/original_data/rev_event_names.h"
#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/nis/nis_rev_manager.h"
#include "game/memory/release_transport.h"
#include "game/audio/nis/nis_rev_detail.h"

namespace nfs::audio {
using namespace nis_rev_detail;
namespace {
NFS_NIS_PACKET void ReleaseBlocks(NISRevManager* self) {
    // The first free word remains pending while +8C is freshly read and freed.
    asm volatile(
        "mov 4(%%esi),%%eax\n\tpush %%eax\n\tcall %P[free]\n\t"
        "mov 0x8c(%%esi),%%eax\n\tpush %%eax\n\tcall %P[free]\n\t"
        "add $8,%%esp"
        : : "S"(self), [free] "i"(&::nfs::memory::runtime::ReleaseUnspecified)
        : "eax", NFS_NIS_CLOBBERS);
}
NFS_NIS_PACKET unsigned FreeAndHash(NISRevManager* self, const char* name) {
    unsigned key;
    // Native pushes the name before publishing data=null; the old free word
    // remains below the hash argument until both cdecl calls have completed.
    asm volatile(
        "mov 4(%%esi),%%eax\n\tpush %%eax\n\tcall %P[free]\n\t"
        "push %[name]\n\tmovl $0,4(%%esi)\n\tcall %P[hash]\n\t"
        "add $8,%%esp"
        : "=a"(key)
        : "S"(self), [name] "m"(name), [free] "i"(&memory::HeapFree),
          [hash] "i"(&::nfs::HashString)
        : NFS_NIS_CLOBBERS);
    return key;
}
NFS_NIS_PACKET void SendRevMessage(void* message, unsigned key) {
    // Keep the identifier in ESI across the constructor's RET16 and publish
    // it on the returned message, which is also the delivery receiver.
    asm volatile(
        "push $0\n\tpush $0\n\tpush $0\n\tpush $0\n\t"
        "mov %[message],%%ecx\n\tcall %P[construct]\n\t"
        "mov %%esi,4(%%eax)\n\tmov %%eax,%%ecx\n\tcall %P[deliver]"
        : : "S"(key), [message] "m"(message),
          [construct] "i"(&MAIEngineRev_MAIEngineRev),
          [deliver] "i"(&frontend::Hermes_Message_Deliver)
        : "eax", NFS_NIS_CLOBBERS);
}
}

NISRevManager* NISRevManager::Construct() {
    auto* const fields = static_cast<volatile NISRevManager*>(this);
    fields->vtable = NFS_AT_INT(rdata_00896C5C, 4);
    for (unsigned i = 0; i != 16; ++i) {
        fields->tracks[i].count = 0;
        fields->tracks[i].samples = nullptr;
    }
    static_cast<NISRevManager* volatile&>(CurrentNISRevManager()) = this;
    fields->data = nullptr;
    fields->auxiliary = nullptr;
    fields->auxiliaryCount = 0;
    fields->ready = 0;
    return this;
}
void NISRevManager::Destroy() {
    auto* const fields = static_cast<volatile NISRevManager*>(this);
    fields->vtable = NFS_AT_INT(rdata_00896C5C, 4);
    static_cast<NISRevManager* volatile&>(CurrentNISRevManager()) = nullptr;
    ReleaseBlocks(this);
    fields->auxiliaryCount = 0;
    fields->vtable = NFS_AT_INT(soundObjectBaseDispatch);
}
NISRevManager* NISRevManager::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0 &&
        reinterpret_cast<unsigned>(this) != 0) {
        memory::HeapFree(this);
    }
    return this;
}
void NISRevManager::Close() {
    const unsigned key = FreeAndHash(this,
        reinterpret_cast<const char*>(NFS_AT(rdata_00896C7C)));
    alignas(4) unsigned char message[0x20];
    SendRevMessage(message, key);
    static_cast<volatile NISRevManager*>(this)->ready = 0;
}
void NISRevManager::Start321Reving() {
    Close();
    const unsigned key = ::nfs::HashString(
        reinterpret_cast<const char*>(NFS_AT(quickRevEventName)));
    alignas(4) unsigned char message[0x20];
    SendRevMessage(message, key);
}
}  // namespace nfs::audio
