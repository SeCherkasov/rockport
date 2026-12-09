#include "game/audio/effects/sfx_object.h"
#include "game/audio/vehicle/aems_engine_sound_detail.h"
#include "game/attrib/database/attribute_entries.h"

namespace nfs::audio {
using namespace aemsenginedetail;
namespace {
void* AttributeHandle(void* owner) {
    const int active = At<int>(owner, 0x34);
    return Field(owner, active != 0 ? 0xd0 : 0x48);
}
// The constants are pending before the first key word is read. Keep the
// source record live through the four sequential packet publications.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PostKey(AemsEngineSound* self, void* record, int mode) {
    unsigned result;
    asm volatile(
        "mov %[record],%%edi\n\tmov %[mode],%%eax\n\t"
        "push $1\n\tpush %%eax\n\tpush $4\n\tpush $1\n\t"
        "mov 0x10(%%edi),%%edx\n\tsub $16,%%esp\n\t"
        "mov %%edx,(%%esp)\n\tmov 0x14(%%edi),%%edx\n\t"
        "mov %%edx,4(%%esp)\n\tmov 0x18(%%edi),%%edx\n\t"
        "mov %%edx,8(%%esp)\n\tmov 0x1c(%%edi),%%edx\n\t"
        "mov %%edx,12(%%esp)\n\tmov %[self],%%ecx\n\tcall %P[post]"
        : "=a"(result)
        : [self] "m"(self), [record] "m"(record), [mode] "m"(mode),
          [post] "i"(&SFXObj::PostAsset)
        : "ecx", "edx", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
}
unsigned AemsEngineSound::PostAttributeEvent() {
    void* const holder = At<void*>(this, 0x18);
    void* const block = AttributeHandle(holder);
    void* value = attrib::GetValuePtr(
        static_cast<attrib::CollectionHandle*>(block), 0x04935eab, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(16);
    void* const name = At<void*>(value, 0xc);
    if (name == nullptr || name == reinterpret_cast<void*>(NFS_AT(sharedZeroSentinel)))
        return reinterpret_cast<unsigned>(name);
    void* const source = At<void*>(this, 0x14);
    At<int>(this, 0x2c) = 0;
    const int kind = At<int>(At<void*>(source, 0x34), 0x228);
    const int mode = kind == 1 || kind == 2 ? 0 : -1;
    void* const freshHolder = At<void*>(this, 0x18);
    At<int>(this, 0x2c) = 1;
    void* const record = At<void*>(AttributeHandle(freshHolder), 8);
    return PostKey(this, record, mode);
}
}
