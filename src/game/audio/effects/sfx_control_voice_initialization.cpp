#include "game/audio/effects/sfx_object.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void NFS_THISCALL SetCsisName_4b8db0(void*, void*);
int Csis_Class_CreateInstance(unsigned, unsigned, void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
int RegisterUnderMutex(void*);

struct __attribute__((may_alias)) SfxControlAllocation {
    void* handle;
    unsigned setting;
    unsigned zero08, zero0c, zero10, zero14;
    unsigned interval;
    unsigned zero1c;
    unsigned ceiling;
    unsigned zero24;
};
static_assert(sizeof(SfxControlAllocation) == 0x28);
namespace {
struct __attribute__((may_alias)) ControlParent {
    unsigned char unknown_00[0x34];
    unsigned char* record;
};
struct __attribute__((may_alias)) ControlSource {
    unsigned char unknown_00[0x14];
    ControlParent* parent;
    unsigned char unknown_18[0x10];
    SfxControlAllocation* control;
    void* voice;
    unsigned reading;
    unsigned char setting;
};
static_assert(offsetof(ControlSource, control) == 0x28);
static_assert(offsetof(ControlSource, voice) == 0x2c);
static_assert(offsetof(ControlSource, reading) == 0x30);
static_assert(offsetof(ControlSource, setting) == 0x34);

// Same accepted raw-FS bridge as MomentStream: the funclet uses the
// registration frame's EBP, independently of an aligned C++ worker.
__attribute__((naked, noipa)) void RollbackControlAllocation() {
    asm volatile("mov -0x10(%%ebp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&RegisterUnderMutex) : "memory", "cc");
}
constexpr platform::NativeCleanupStep kControlSteps[] = {{-1, &RollbackControlAllocation}};
constexpr platform::NativeCleanupPlan kControlPlan{kControlSteps};
} // namespace

unsigned SFXObj::ControlSetting(SFXObj* self) {
    const unsigned setting = reinterpret_cast<volatile ControlSource*>(self)->setting;
    return setting > 15u ? 15u : setting;
}
unsigned SFXObj::InitializeControlWords(SfxControlAllocation* control, unsigned setting) {
    auto* const node = static_cast<volatile SfxControlAllocation*>(control);
    node->setting = setting;
    node->zero08 = 0;
    node->zero0c = 0;
    node->zero10 = 0;
    node->zero14 = 0;
    node->interval = 25000;
    node->zero1c = 0;
    node->ceiling = 32767;
    node->zero24 = 0;
    return setting;
}
unsigned long long SFXObj::FirstVoiceBinding(SFXObj* self, const volatile unsigned* output) {
    auto* const source = reinterpret_cast<volatile ControlSource*>(self);
    const unsigned reading = *output;
    ControlParent* const parent = source->parent;
    // The held parent is read before this publication can alias it.
    source->reading = reading;
    unsigned char* const record = static_cast<volatile ControlParent*>(parent)->record;
    void* const voice = source->voice;
    return (static_cast<unsigned long long>(reinterpret_cast<unsigned>(voice)) << 32) |
           (reinterpret_cast<unsigned>(record) + 0x40u);
}
unsigned long long SFXObj::NextVoiceBinding(SFXObj* self, unsigned offset) {
    auto* const source = reinterpret_cast<volatile ControlSource*>(self);
    ControlParent* const parent = source->parent;
    unsigned char* const record = static_cast<volatile ControlParent*>(parent)->record;
    void* const voice = source->voice;
    return (static_cast<unsigned long long>(reinterpret_cast<unsigned>(voice)) << 32) |
           (reinterpret_cast<unsigned>(record) + offset);
}

unsigned NFS_THISCALL SFXObj::InitializeControlVoice(SFXObj*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-24\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "mov %%ecx,%%edi\n\tmov 40(%%edi),%%eax\n\txor %%ebp,%%ebp\n\tcmp %%ebp,%%eax\n\tjne 9f\n\t"
        // World is held before the conditional original ESI home exists.
        "mov %[world],%%ecx\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-32\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[note]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "push $40\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[allocate]\n\tmov %%eax,%%esi\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "mov %%esi,12(%%esp)\n\tcmp %%ebp,%%esi\n\tmov %%ebp,24(%%esp)\n\tje 4f\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[setting]\n\tadd $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-36\n\tlea 4(%%esi),%%ebx\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $%c[device]\n\t.cfi_adjust_cfa_offset 4\n\t"
        // Publish the nine words with all three native Submit words in place.
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[words]\n\tadd $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        "call %P[submit]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tcmp %%ebp,%%eax\n\tjge 3f\n\t"
        "push $%c[retry]\n\t.cfi_adjust_cfa_offset 4\n\tmov $%c[device],%%ecx\n\t"
        "call %P[select]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $%c[device]\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[submit]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "3: pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tjmp 5f\n\t4: xor %%esi,%%esi\n\t"
        "5: mov %%esi,40(%%edi)\n\tmov (%%esi),%%ecx\n\tcmp %%ebp,%%ecx\n\t"
        "movl $-1,24(%%esp)\n\tmov %%ebp,12(%%esp)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tje 6f\n\t"
        "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[read]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "6: sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tlea 104(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[first]\n\tadd $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        // Private typed helpers return record-address EAX and held voice EDX.
        // Only this boundary invokes unknown virtual returns, preserving EAX.
        "mov %%edx,%%ecx\n\tmov (%%ecx),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *56(%%edx)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tpush $16\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[next]\n\t"
        "add $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        "mov %%edx,%%ecx\n\tmov (%%ecx),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *60(%%edx)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tpush $80\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[next]\n\t"
        "add $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
        "mov %%edx,%%ecx\n\tmov (%%ecx),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *64(%%edx)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "9: mov 12(%%esp),%%ecx\n\tpop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tmov %%ecx,%%fs:0\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: [handler] "i"(&platform::NativeCleanupHandler<kControlPlan>),
           [world] "m"(*reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8))),
           [device] "i"(NFS_AT_INT(bss_009148D4)), [retry] "i"(NFS_AT_INT(data_008F02A8)),
           [note] "i"(&SetCsisName_4b8db0), [allocate] "i"(&MessageBankRuntime::AllocateNodeLocked),
           [setting] "i"(&ControlSetting), [words] "i"(&InitializeControlWords),
           [submit] "i"(&Csis_Class_CreateInstance), [select] "i"(&Guarded_83198b),
           [read] "i"(&MessageBankNodeLists::ReadReferenceCount),
           [first] "i"(&FirstVoiceBinding), [next] "i"(&NextVoiceBinding) : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004ddea0, nfs::audio::SFXObj::InitializeControlVoice);
NFS_DIAGNOSTIC_CODE(0x004ddea0, nfs::audio::SFXObj::InitializeControlVoice);
NFS_BIND_CODE(0x0086cc60, nfs::audio::RollbackControlAllocation);
NFS_DIAGNOSTIC_CODE(0x0086cc60, nfs::audio::RollbackControlAllocation);
