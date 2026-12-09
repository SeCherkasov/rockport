#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/parameter_glide.h"
#include "game/audio/voices/voice_channel_map.h"
#include "game/audio/nodes/audio_node_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
using Half = short __attribute__((may_alias));
constexpr auto kLevelScaleAddress = &audioVoiceLaneStorage.levelScale;
unsigned Cell(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
unsigned Character(unsigned address) { return *reinterpret_cast<volatile Byte*>(address); }
unsigned long long Pair(unsigned low, unsigned high) {
    return static_cast<unsigned long long>(high) << 32 | low;
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned long long AudioParameterGlide::AdvanceAndOwner(unsigned glide) {
    // FST publishes f32 while the sum remains on ST0 for the comparison.
    // Reload step after that store: the value/step cells may alias. Keep both
    // FCOMP status tests, including unordered step and unordered sum behavior.
    asm volatile("flds 32(%[glide])\n\tfadds 8(%[glide])\n\tfsts 8(%[glide])\n\t"
        "flds 32(%[glide])\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\t"
        "fcomps 28(%[glide])\n\ttestb $5,%%ah\n\tfnstsw %%ax\n\tjp 1f\n\t"
        "testb $65,%%ah\n\tjp 3f\n\tjmp 2f\n\t1:\n\ttestb $1,%%ah\n\tjnz 3f\n\t"
        "2:\n\tmov 28(%[glide]),%%eax\n\tfldz\n\tfstps 32(%[glide])\n\t"
        "mov %%eax,8(%[glide])\n\t3:"
        :: [glide] "r"(glide) : "eax", "cc", "memory", "st", "st(1)");
    const unsigned slot = Character(glide + 5u);
    const unsigned owner = glide - slot * 0x24u - 0x13cu;
    const unsigned handle = Cell(owner + 4u);
    return Pair(owner, handle);
}

// The native EDI home is created only for a valid voice, after reading kind.
// The slot is deliberately read again after ValidateHandle has returned.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long AudioParameterGlide::ResolveVoiceRecord(unsigned voice,
    unsigned glide, volatile unsigned* frame, unsigned savedEdi) {
    const unsigned voices = Cell(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
    const unsigned record = voices + voice * 0x90u;
    const unsigned kind = Character(record + 0x23u);
    frame[-1] = savedEdi;
    const unsigned slot = Character(glide + 5u);
    const unsigned entry = static_cast<unsigned>(VoiceChannelMap::ReadVolatile(kind, slot));
    return Pair(record, entry);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned long long AudioParameterGlide::ChildRecord(unsigned record,
    unsigned mapEntry, unsigned voices) {
    const unsigned child = static_cast<unsigned>(
        *reinterpret_cast<volatile Half*>(record + mapEntry * 2u + 4u));
    return Pair(child, voices + child * 0x90u);
}

// Only this front owns the physical ESI/conditional EDI cells and native
// provider packets. Private helper packets stay below S-14h, leaving native
// S-8h argument/EDI and S-Ch return cells untouched until their own stages.
__attribute__((naked, noipa))
unsigned AudioParameterGlide::Tick(void*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 8(%%esp),%%esi\n\tsub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[advance]\n\t"
        "lea 20(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[validate]\n\t"
        "test %%eax,%%eax\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tjl 3f\n\t"
        "mov %%esp,%%ecx\n\tsub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[resolve]\n\t.cfi_offset 7,-12\n\tcmp $-128,%%edx\n\tmov 28(%%esp),%%edi\n\t"
        ".cfi_restore 7\n\t.cfi_remember_state\n\tje 2f\n\t"
        // Derive the already-held voices base; do not reread the global.
        "imul $144,(%%esp),%%ecx\n\tneg %%ecx\n\tadd %%eax,%%ecx\n\t"
        "lea 32(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[child]\n\tlea 28(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        // FLD precedes the native child push; FST/FMUL/FSTP follow it.
        "flds 8(%%esi)\n\tmov %%eax,%%ecx\n\tmov %%edx,%%eax\n\tpush %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tfsts 56(%%eax)\n\tfmuls %c[levelScale]\n\t"
        "fstps 72(%%eax)\n\tcall %P[publish]\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "jmp 3f\n\t2:\n\t.cfi_restore_state\n\tlea 32(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        // FNSTSW modifies AX only; keep the actual full prior EAX above it.
        "3:\n\tflds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tflds 32(%%esi)\n\tfucompp\n\tfnstsw %%ax\n\t"
        "testb $68,%%ah\n\tjp 4f\n\tadd $12,%%esi\n\tpush %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov $" NFS_ASM_AT(bss_009C1B5C, +0x0, 0x009c1b5c) ",%%ecx\n\tcall %P[unlink]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "4:\n\tpop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [levelScale] "i"(kLevelScaleAddress),
           [advance] "i"(&AdvanceAndOwner), [validate] "i"(&ValidateHandle_81f7cb),
           [resolve] "i"(&ResolveVoiceRecord), [child] "i"(&ChildRecord),
           [publish] "i"(&VoiceDescriptionTable::PublishSlots), [unlink] "i"(&AudioNodeList::Unlink)
        : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081bce6, nfs::audio::AudioParameterGlide::Tick);
NFS_DIAGNOSTIC_CODE(0x0081bce6, nfs::audio::AudioParameterGlide::Tick);
