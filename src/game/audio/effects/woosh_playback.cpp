#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/effects/sfxobj_woosh.h"
#include "game/audio/curves/sound_curves.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep24 {
void DescribeCode_4dd540(int, int*, int*, int*);
}
namespace nfs::audio {
namespace {
typedef unsigned Word __attribute__((may_alias));
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Boundary> Boundary* Slot(void* object, unsigned offset) {
    void* const table = Field<void*>(object, 0);
    return reinterpret_cast<Boundary*>(Field<unsigned>(table, offset));
}
using ParameterBoundary = void NFS_THISCALL(void*, unsigned);
// The caller at 004DD740 consumes physical ST0 before a binary32 spill.
using SampleBoundary = long double NFS_THISCALL(void*, unsigned);
using StitchBoundary = unsigned NFS_THISCALL(void*, unsigned, unsigned);
using AllocateBoundary = void*(unsigned);
using ConstructBoundary = void* NFS_THISCALL(void*, unsigned);
using PlayBoundary = void NFS_THISCALL(void*, void*);
using PlaybackResult = unsigned long long;
struct PlaybackFrame {
    unsigned savedEsi, savedEbp;
    volatile float level;
    volatile int count, spread, first;
    volatile unsigned previous;
    unsigned handler;
    volatile int state;
};
struct RowPacket { volatile unsigned code, first, spread, count; };
struct StitchPacket { volatile unsigned ring, index; };
static_assert(offsetof(PlaybackFrame, level) == 8);
static_assert(offsetof(PlaybackFrame, count) == 0x0c);
static_assert(offsetof(PlaybackFrame, spread) == 0x10);
static_assert(offsetof(PlaybackFrame, first) == 0x14);
static_assert(offsetof(PlaybackFrame, previous) == 0x18);
static_assert(offsetof(PlaybackFrame, state) == 0x20);

__attribute__((naked, noipa)) void ReleaseAllocation() {
    asm volatile("mov -0x10(%%ebp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4918480)
                 "\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 ::: "eax", "ecx", "memory");
    __builtin_unreachable();
}
constexpr platform::NativeCleanupStep kPlaybackSteps[] = {{-1, &ReleaseAllocation}};
constexpr platform::NativeCleanupPlan kPlaybackPlan{kPlaybackSteps};

// Native IDIV retains its divide-error behavior, including INT_MIN/-1.
int Remainder(int value, int divisor) {
    int quotient, remainder;
    asm volatile("cltd\n\tidivl %3" : "=&a"(quotient), "=&d"(remainder)
                 : "0"(value), "rm"(divisor) : "cc");
    return remainder;
}
void Advance(unsigned address, int count) {
    const int remainder = Remainder(Global<int>(address), count);
    Global<unsigned>(address) = static_cast<unsigned>(remainder) + 1u;
}

class WooshPlayback {
public:
    WooshPlayback(SFXObj_Woosh* owner, PlaybackFrame& frame)
        : owner_(owner), frame_(frame) {}

    void* PrepareSource() const {
        void* const callback = Field<void*>(owner_, 0x10);
        if (callback != nullptr) Field<unsigned>(callback, 0x3c) = 1;
        const unsigned position = Field<unsigned>(owner_, 0x48) + 0x60u;
        void* controller = Field<void*>(owner_, 0x4c);
        auto* const setPosition = Slot<ParameterBoundary>(controller, 0x38);
        PendingWord() = position;
        setPosition(controller, PendingWord());
        controller = Field<void*>(owner_, 0x4c);
        auto* const setDirection = Slot<ParameterBoundary>(controller, 0x40);
        PendingWord() = 0;
        setDirection(controller, PendingWord());

        void* const source = Field<void*>(owner_, 0x48);
        PendingWord() = Field<unsigned>(source, 0x58);
        const long double sampled = nfs::CodeAt<SampleBoundary>(0x004ba590)(
            &sound_curves::TunnelSpeed(), PendingWord());
        BoundLevel(sampled);
        // Native captures this before saving EBX/EDI and reading the row code.
        return Field<void*>(owner_, 0x48);
    }

    void* SelectAndAllocate(void* source) const {
        const int code = Field<int>(source, 0x50);
        auto* const row = reinterpret_cast<RowPacket*>(Address() - 24);
        row->count = reinterpret_cast<unsigned>(&frame_.count);
        row->spread = reinterpret_cast<unsigned>(&frame_.spread);
        row->first = reinterpret_cast<unsigned>(&frame_.first);
        row->code = static_cast<unsigned>(code);
        nfs::sweep24::DescribeCode_4dd540(static_cast<int>(row->code),
            reinterpret_cast<int*>(row->first), reinterpret_cast<int*>(row->spread),
            reinterpret_cast<int*>(row->count));
        const int count = frame_.count;
        AdvanceRow(code, count);

        const int counter = Global<int>(NFS_AT(bss_00914AC0));
        int shift, turn;
        // FILD precedes the native IDIV. The two multiplications stay wide
        // through the accepted ST0-to-integer conversion boundary.
        asm volatile("fildl %3\n\tcltd\n\tidivl %5\n\t"
                     "fmuls %4\n\tfmuls %6\n\tmov %%edx,%%ebx\n\tcall "
                     NFS_ASM_TRUNCATE_X87
                     : "=&a"(shift), "=&b"(turn)
                     : "0"(counter), "m"(frame_.spread), "m"(frame_.level),
                       "r"(count), "m"(Global<float>(NFS_AT(rdata_008987A4)))
                     : "ecx", "edx", "cc", "memory", "st", "st(1)");
        void* const world = Global<void*>(NFS_AT(bss_00911FA8));
        const unsigned index = static_cast<unsigned>(turn) -
            static_cast<unsigned>(shift) * static_cast<unsigned>(count) +
            static_cast<unsigned>(frame_.first);
        void* const bank = Field<void*>(world, 0x88);
        auto* const packet = reinterpret_cast<StitchPacket*>(Address() - 16);
        packet->index = index;
        packet->ring = 1;
        Global<unsigned>(NFS_AT(bss_00914AC0)) = static_cast<unsigned>(turn) + 1u;
        const unsigned stitch = nfs::CodeAt<StitchBoundary>(0x004ba760)(
            bank, packet->ring, packet->index);
        auto& bytes = *reinterpret_cast<volatile unsigned*>(Address() - 12);
        bytes = 0x6c;
        Field<unsigned>(owner_, 0x28) = stitch;
        Field<unsigned>(owner_, 0x38) = 0;
        Field<unsigned>(owner_, 0x34) = 0;
        Field<unsigned>(owner_, 0x30) = 0;
        void* const allocation = nfs::CodeAt<AllocateBoundary>(0x004b0cc0)(bytes);
        // Reuses the row's first cell, exactly where the EH action reads it.
        *reinterpret_cast<volatile unsigned*>(&frame_.first) =
            reinterpret_cast<unsigned>(allocation);
        return allocation;
    }

    PlaybackResult Begin(void* allocation) const {
        void* wrapper = nullptr;
        if (allocation != nullptr) {
            PendingWord() = Field<unsigned>(owner_, 0x28);
            wrapper = nfs::CodeAt<ConstructBoundary>(0x004b0c50)(allocation, PendingWord());
        }
        PendingWord() = reinterpret_cast<unsigned>(owner_) + 0x2c;
        frame_.state = -1;
        Field<void*>(owner_, 0x44) = wrapper;
        nfs::CodeAt<PlayBoundary>(0x004cf520)(
            wrapper, reinterpret_cast<void*>(PendingWord()));
        unsigned result;
        // The level is loaded before the first voice read/store. Reload the
        // voice after conversion, and preserve the full integer shift/clamp.
        asm volatile("flds %2\n\tmov 0x0c(%1),%%eax\n\t"
                     "movl $0x7fff,0x2c(%%eax)\n\tcall " NFS_ASM_TRUNCATE_X87
                     "\n\tshl $8,%%eax\n\ttest %%eax,%%eax\n\tjg 1f\n\t"
                     "xor %%eax,%%eax\n\tjmp 2f\n1:\n\tcmp $0x7fff,%%eax\n\t"
                     "jle 2f\n\tmov $0x7fff,%%eax\n2:\n\t"
                     "mov 0x0c(%1),%%ecx\n\tsar $15,%%eax\n\tmov %%eax,0x30(%%ecx)"
                     : "=&a"(result) : "r"(owner_), "m"(frame_.level)
                     : "ecx", "edx", "cc", "memory", "st", "st(1)");
        const unsigned previous = frame_.previous;
        return (static_cast<PlaybackResult>(previous) << 32) | result;
    }
private:
    unsigned Address() const { return reinterpret_cast<unsigned>(&frame_); }
    volatile unsigned& PendingWord() const {
        return *reinterpret_cast<volatile unsigned*>(Address() - 4);
    }
    void BoundLevel(long double sampled) const {
        void* world;
        // FST retains the wide sample for each comparison. Only the native
        // reloads consume binary32, including unordered clamp outcomes.
        asm volatile("fsts %1\n\tfcomps %3\n\tfnstsw %%ax\n\t"
                     "test $0x41,%%ah\n\tjne 1f\n\tflds %1\n\tflds %4\n\t"
                     "fcomps %1\n\tfnstsw %%ax\n\ttest $5,%%ah\n\tjp 2f\n\t"
                     "fstp %%st(0)\n\tflds %4\n\tjmp 2f\n1:\n\tflds %3\n2:\n\t"
                     "fmuls %5\n\tfsts %1\n\tfcomps %3\n\tfnstsw %%ax\n\t"
                     "test $0x41,%%ah\n\tjne 3f\n\tflds %1\n\tflds %5\n\t"
                     "fcomps %1\n\tfnstsw %%ax\n\ttest $5,%%ah\n\tjp 4f\n\t"
                     "fstp %%st(0)\n\tflds %5\n\tjmp 4f\n3:\n\tflds %3\n4:\n\t"
                     "mov %6,%%eax\n\tfstps %1"
                     : "=&a"(world), "=m"(frame_.level)
                     : "t"(sampled), "m"(Global<float>(NFS_AT(sharedFloatZero))),
                       "m"(Global<float>(NFS_AT(sharedFloat0p99))),
                       "m"(Global<float>(NFS_AT(sharedSignedByteMaximum))),
                       "m"(Global<void*>(NFS_AT(bss_00911FA8)))
                     : "cc", "memory", "st", "st(1)");
        if (Field<int>(world, 0x70) == 10)
            *reinterpret_cast<volatile Word*>(&frame_.level) = 0x42700000;
    }
    void AdvanceRow(int code, int count) const {
        switch (code) {
        case 4: case 6:
            Advance(NFS_AT(bss_00914ADC), count);
            [[fallthrough]];
        case 5: case 7:
            Advance(NFS_AT(bss_00914AD8), count);
            [[fallthrough]];
        case 2:
            Advance(NFS_AT(bss_00914AD4), count);
            [[fallthrough]];
        case 8:
            Advance(NFS_AT(bss_00914AD0), count);
            [[fallthrough]];
        case 3:
            Advance(NFS_AT(bss_00914ACC), count);
            [[fallthrough]];
        case 9:
            Advance(NFS_AT(bss_00914AC8), count);
            [[fallthrough]];
        case 12: {
            void* const voice = Field<void*>(owner_, 0x0c);
            const int counter = Global<int>(NFS_AT(bss_00914AC4));
            Field<unsigned>(voice, 0x34) = 0x7fff;
            Global<unsigned>(NFS_AT(bss_00914AC4)) =
                static_cast<unsigned>(Remainder(counter, count)) + 1u;
            break;
        }
        default: break;
        }
    }
    SFXObj_Woosh* owner_;
    PlaybackFrame& frame_;
};

__attribute__((noipa, force_align_arg_pointer)) void* NFS_THISCALL
PrepareIncoming(SFXObj_Woosh* owner, PlaybackFrame* frame) {
    return WooshPlayback(owner, *frame).PrepareSource();
}
__attribute__((noipa, force_align_arg_pointer)) void* NFS_THISCALL
SelectIncoming(SFXObj_Woosh* owner, PlaybackFrame* frame, void* source) {
    return WooshPlayback(owner, *frame).SelectAndAllocate(source);
}
__attribute__((noipa, force_align_arg_pointer)) PlaybackResult NFS_THISCALL
BeginIncoming(SFXObj_Woosh* owner, PlaybackFrame* frame, void* allocation) {
    return WooshPlayback(owner, *frame).Begin(allocation);
}
} // namespace

__attribute__((naked, noipa)) unsigned NFS_THISCALL SFXObj_Woosh::Start(SFXObj_Woosh*) {
    asm volatile(
        "mov %%fs:0,%%eax\n\tpush $-1\n\t.cfi_def_cfa_offset 8\n\t"
        "push $%c0\n\t.cfi_def_cfa_offset 12\n\tpush %%eax\n\t.cfi_def_cfa_offset 16\n\t"
        "mov %%esp,%%fs:0\n\tsub $16,%%esp\n\t.cfi_def_cfa_offset 32\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 36\n\t.cfi_offset 5,-36\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 40\n\t.cfi_offset 6,-40\n\t"
        "mov %%ecx,%%esi\n\txor %%ebp,%%ebp\n\tmov %%esp,%%eax\n\t"
        "sub $32,%%esp\n\t.cfi_def_cfa_offset 72\n\tpush %%eax\n\t"
        ".cfi_def_cfa_offset 76\n\tcall %P1\n\t.cfi_def_cfa_offset 72\n\t"
        "add $32,%%esp\n\t.cfi_def_cfa_offset 40\n\t"
        "push %%ebx\n\t.cfi_def_cfa_offset 44\n\t.cfi_offset 3,-44\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 48\n\t.cfi_offset 7,-48\n\t"
        "lea 8(%%esp),%%edx\n\tsub $32,%%esp\n\t.cfi_def_cfa_offset 80\n\t"
        "push %%eax\n\t.cfi_def_cfa_offset 84\n\tpush %%edx\n\t.cfi_def_cfa_offset 88\n\t"
        "mov %%esi,%%ecx\n\tcall %P2\n\t.cfi_def_cfa_offset 80\n\t"
        "add $32,%%esp\n\t.cfi_def_cfa_offset 48\n\tpop %%edi\n\t"
        ".cfi_def_cfa_offset 44\n\t.cfi_restore 7\n\tmovl $0,0x24(%%esp)\n\t"
        "pop %%ebx\n\t.cfi_def_cfa_offset 40\n\t.cfi_restore 3\n\t"
        "mov %%esp,%%edx\n\tsub $16,%%esp\n\t.cfi_def_cfa_offset 56\n\t"
        "push %%eax\n\t.cfi_def_cfa_offset 60\n\tpush %%edx\n\t.cfi_def_cfa_offset 64\n\t"
        "mov %%esi,%%ecx\n\tcall %P3\n\t.cfi_def_cfa_offset 56\n\t"
        "add $16,%%esp\n\t.cfi_def_cfa_offset 40\n\tmov %%edx,%%ecx\n\t"
        "pop %%esi\n\t.cfi_def_cfa_offset 36\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_def_cfa_offset 32\n\t.cfi_restore 5\n\t"
        "mov %%ecx,%%fs:0\n\tadd $28,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        :: "i"(&platform::NativeCleanupHandler<kPlaybackPlan>), "i"(&PrepareIncoming), "i"(&SelectIncoming), "i"(&BeginIncoming));
    __builtin_unreachable();
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004dd6f0, nfs::audio::SFXObj_Woosh::Start);
NFS_DIAGNOSTIC_CODE(0x004dd6f0, nfs::audio::SFXObj_Woosh::Start);
