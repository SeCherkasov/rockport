#include "game/audio/formats/audio_parameter_record.h"
#include "core/hook.h"
#include <cstddef>
namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) Parameters {
    unsigned char unk_00, unk_01, unk_02, unk_03, unk_04, unk_05;
    unsigned short unk_06, unk_08, unk_0a, unk_0c, unk_0e, unk_10, unk_12, unk_14, unk_16;
};
static_assert(sizeof(Parameters) == 0x18);
static_assert(offsetof(Parameters, unk_14) == 0x14);
static_assert(offsetof(Parameters, unk_0c) == 0x0c);
}
__attribute__((noipa, force_align_arg_pointer)) int AudioParameterRecord::ResetIncoming(void* record) {
    auto& fields = *static_cast<volatile Parameters*>(record);
    fields.unk_14 = static_cast<unsigned short>(fields.unk_14 | 0xffffu);
    fields.unk_02 = 0x3c;
    fields.unk_0c = 0x1000;
    fields.unk_0e = 0x1000;
    fields.unk_10 = 0x1000;
    fields.unk_16 = 0;
    fields.unk_03 = 0x7f;
    fields.unk_00 = 0x7f;
    fields.unk_04 = 0x7f;
    fields.unk_01 = 0x40;
    fields.unk_05 = 0;
    fields.unk_08 = 0;
    fields.unk_0a = 0;
    return 0;
}
__attribute__((naked, noipa)) int AudioParameterRecord::Reset(void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\tadd $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&AudioParameterRecord::ResetIncoming) : "memory");
}
}
NFS_BIND_CODE(0x0081d582, nfs::audio::AudioParameterRecord::Reset);
NFS_DIAGNOSTIC_CODE(0x0081d582, nfs::audio::AudioParameterRecord::Reset);
