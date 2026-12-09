#include "game/audio/streams/sfxobj_momentstrm.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/speech/speech_module.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/attrib/instances/attrib.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle*);
void* DefaultValuePtr(unsigned);
}
namespace nfs::audio {
void* Slot_6ff2d0(int);
int NFS_THISCALL SetStreamFlags_6ff7e0(void*);
int Guarded_831a2a(void*, void*);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using Handle = nfs::attrib::CollectionHandle;
using BindBoundary = Handle* NFS_THISCALL(Handle*, unsigned, unsigned, void*);
using ValueBoundary = void* NFS_THISCALL(Handle*, unsigned, unsigned);
using ParentBoundary = unsigned NFS_THISCALL(Handle*);
using ModuleCall = unsigned NFS_THISCALL(void*, unsigned);
using PlayBoundary = void NFS_THISCALL(void*, unsigned, unsigned (*)(), unsigned);

__attribute__((naked, noipa)) unsigned NFS_THISCALL ReleaseResult(Handle*) {
    asm volatile("jmp %P0" :: "i"(&nfs::attrib::HandleRelease));
    __builtin_unreachable();
}
struct CompletionFrame {
    Handle moment;
    unsigned previous;
    unsigned handler;
    volatile int state;
};
struct PlaybackFrame {
    unsigned savedRegisters[3];
    unsigned work[4];
    Handle moment;
    unsigned reserved;
    unsigned previous;
    unsigned handler;
    volatile int state;
};
struct PlaybackInput {
    volatile unsigned x, y, z, unused, name;
};
static_assert(sizeof(Handle) == 0x14);
static_assert(offsetof(CompletionFrame, previous) == 0x14);
static_assert(offsetof(CompletionFrame, state) == 0x1c);
static_assert(offsetof(PlaybackFrame, moment) == 0x1c);
static_assert(offsetof(PlaybackFrame, previous) == 0x34);
static_assert(offsetof(PlaybackFrame, state) == 0x3c);

__attribute__((naked, noipa)) void UnwindCompletion() {
    asm volatile("lea -0x20(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(5100064)
                 ::: "ecx");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void UnwindPlayback() {
    asm volatile("lea -0x24(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(5100064)
                 ::: "ecx");
    __builtin_unreachable();
}
constexpr platform::NativeCleanupStep kCompletionStep[] = {{-1, &UnwindCompletion}};
constexpr platform::NativeCleanupPlan kCompletionPlan{kCompletionStep};
constexpr platform::NativeCleanupStep kPlaybackStep[] = {{-1, &UnwindPlayback}};
constexpr platform::NativeCleanupPlan kPlaybackPlan{kPlaybackStep};

class MomentPlayback {
public:
    explicit MomentPlayback(SFXObj_MomentStrm* stream) : stream_(stream) {}

    // The native copies use different incoming homes at different stages.
    // Keep those reads, the coordinate publication, and the wide radius
    // calculation together: the work cells overlap the later directory pair.
    float PublishPointAndRadius(PlaybackFrame& frame, PlaybackInput& input) const {
        asm volatile(
            "flds 0(%[in])\n\t"
            "mov 16(%[in]),%%ecx\n\t"
            "fchs\n\t"
            "mov 8(%[in]),%%edx\n\t"
            "fstps 0x554(%[self])\n\t"
            "mov %%ecx,0x580(%[self])\n\t"
            "mov 0(%[in]),%%ecx\n\t"
            "mov %%edx,0x550(%[self])\n\t"
            "movl $0,0x58c(%[self])\n\t"
            "mov 4(%[in]),%%eax\n\t"
            "mov %%eax,0x558(%[self])\n\t"
            "movl $0,0x560(%[self])\n\t"
            "movl $0,0x564(%[self])\n\t"
            "movl $0,0x568(%[self])\n\t"
            "mov %%ecx,0x10(%[frame])\n\t"
            "flds 0x10(%[frame])\n\t"
            "movl $0,0x570(%[self])\n\t"
            "movl $0,0x574(%[self])\n\t"
            "movl $0,0x578(%[self])\n\t"
            "fsubs %c[ox]\n\t"
            "mov %%eax,%%edx\n\t"
            "mov 8(%[in]),%%eax\n\t"
            "mov %%edx,0x14(%[frame])\n\t"
            "flds 0x14(%[frame])\n\t"
            "fsubs %c[oy]\n\t"
            "mov %%eax,0x18(%[frame])\n\t"
            "flds 0x18(%[frame])\n\t"
            "fsubs %c[oz]\n\t"
            "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
            "fld %%st(2)\n\tfmul %%st(3),%%st\n\t"
            "faddp %%st,%%st(1)\n\t"
            "fld %%st(3)\n\tfmul %%st(4),%%st\n\t"
            "faddp %%st,%%st(1)\n\t"
            "fstps 0x10(%[frame])\n\t"
            "fstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
            :: [self] "r"(stream_), [in] "r"(&input), [frame] "r"(&frame),
               [ox] "i"(::nfs::math::zeroVectorOperandAddress<0>),
               [oy] "i"(::nfs::math::zeroVectorOperandAddress<1>),
               [oz] "i"(::nfs::math::zeroVectorOperandAddress<2>)
            : "eax", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");
        return __builtin_bit_cast(float, Field<unsigned>(&frame, 0x10));
    }

    void PublishNear(float squared) const {
        const long double distance = nfs::math::SquareRootRaw(squared);
        unsigned short status;
        asm volatile("fcomps %2\n\tfnstsw %%ax"
                     : "=a"(status) : "t"(distance),
                       "m"(Global<float>(NFS_AT(sharedUnitAndBaseInterface))) : "st", "memory");
        Field<unsigned char>(stream_, 0x588) =
            ((status & 0x100) != 0) != ((status & 0x400) != 0);
    }

    void ResolveDirectory(PlaybackFrame& frame) const {
        void* const data = reinterpret_cast<void*>(Field<unsigned>(&frame.moment, 8));
        const unsigned second = Field<unsigned>(data, 4);
        const unsigned first = Field<unsigned>(data, 0);
        Field<unsigned>(&frame, 0x10) = first;
        Field<unsigned>(&frame, 0x14) = second;
        void* const function = reinterpret_cast<void*>(NFS_AT(bss_00914A54));
        void* const pair = &frame.work[1];
        if (Guarded_831a2a(function, pair) < 0) {
            MessageBankDirectoryLookup::FindFunctionLocked(
                function, reinterpret_cast<void*>(NFS_AT(data_008F0368)));
            Guarded_831a2a(function, pair);
        }
    }

    void StartChannel(void* module, PlaybackFrame& frame) const {
        (void)static_cast<SpeechModule*>(module)->CancelPendingRequest();
        auto* channel = reinterpret_cast<SoundStreamBuffer*>(
            Field<unsigned>(module, 0x2c) + 4);
        channel->Stop();
        void* const data = reinterpret_cast<void*>(Field<unsigned>(&frame.moment, 8));
        Field<unsigned>(stream_, 0x544) = Field<unsigned>(data, 8);
        void* value = nfs::CodeAt<ValueBoundary>(0x00454810)(
            &frame.moment, 0xc4e7f7c2, 0);
        if (value == nullptr) value = nfs::attrib::DefaultValuePtr(1);
        Field<unsigned char>(stream_, 0x548) = Field<unsigned char>(value, 0);
        Global<unsigned char>(NFS_AT(bss_00914354)) = 0;
        Field<unsigned>(stream_, 0x584) = 0;
        void* const table = reinterpret_cast<void*>(Field<unsigned>(module, 0));
        auto* play = reinterpret_cast<PlayBoundary*>(Field<unsigned>(table, 0x28));
        play(module, 5, &SFXObj_MomentStrm::CompletePlayback, 0);
    }
private:
    SFXObj_MomentStrm* stream_;
};

__attribute__((noipa, force_align_arg_pointer)) unsigned NFS_THISCALL
PlaybackIncoming(SFXObj_MomentStrm* stream, PlaybackFrame* frame, PlaybackInput* input) {
    nfs::CodeAt<BindBoundary>(0x004e6b40)(&frame->moment, input->name, 0, nullptr);
    frame->state = 0;
    void* const module = Slot_6ff2d0(0);
    const MomentPlayback playback(stream);
    playback.PublishNear(playback.PublishPointAndRadius(*frame, *input));
    playback.ResolveDirectory(*frame);
    playback.StartChannel(module, *frame);
    frame->state = -1;
    return ReleaseResult(&frame->moment);
}

__attribute__((noipa, force_align_arg_pointer)) unsigned CompletionIncoming(CompletionFrame* frame, unsigned entryResult) {
    if (static_cast<unsigned char>(entryResult) != 0) return entryResult;
    auto* stream = Global<SFXObj_MomentStrm*>(NFS_AT(bss_0091435C));
    if (stream != nullptr) {
        const unsigned name = Field<unsigned>(stream, 0x580);
        nfs::CodeAt<BindBoundary>(0x004e6b40)(&frame->moment, name, 0, nullptr);
        frame->state = 0;
        if (nfs::CodeAt<ParentBoundary>(0x004546a0)(&frame->moment) == 0x5a3e90b0) {
            stream = Global<SFXObj_MomentStrm*>(NFS_AT(bss_0091435C));
            void* const block = reinterpret_cast<void*>(Field<unsigned>(stream, 0x0c));
            Field<unsigned>(block, 0x14) = 0x7fff;
        }
        frame->state = -1;
        ReleaseResult(&frame->moment);
    }
    void* module = Slot_6ff2d0(0);
    void* const table = reinterpret_cast<void*>(Field<unsigned>(module, 0));
    auto* select = reinterpret_cast<ModuleCall*>(Field<unsigned>(table, 0x44));
    select(module, 2);
    module = Slot_6ff2d0(0); // The selection callback can replace the module.
    const unsigned result = SetStreamFlags_6ff7e0(module);
    Global<unsigned>(NFS_AT(bss_00914358)) = 0x40000000;
    return result;
}
} // namespace

__attribute__((naked, noipa)) unsigned NFS_THISCALL SFXObj_MomentStrm::StartPlayback(
    SFXObj_MomentStrm*, MomentPointWords, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tpush $-1\n\tpush $%c0\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\tmov %%esp,%%fs:0\n\t"
        "sub $0x28,%%esp\n\tpush %%ebx\n\t"
        ".cfi_escape 0x10,3,8,0x75,0,0x09,0xf0,0x1a,0x11,0x48,0x22\n\t"
        "push %%esi\n\t"
        ".cfi_escape 0x10,6,8,0x75,0,0x09,0xf0,0x1a,0x11,0x44,0x22\n\t"
        "push %%edi\n\t"
        ".cfi_escape 0x10,7,8,0x75,0,0x09,0xf0,0x1a,0x11,0x40,0x22\n\t"
        "lea 8(%%ebp),%%edx\n\tmov %%esp,%%eax\n\t"
        "push %%edx\n\tpush %%eax\n\tcall %P1\n\t"
        "mov 0x34(%%esp),%%ecx\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "mov %%ecx,%%fs:0\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\tret $20"
        :: "i"(&platform::NativeCleanupHandler<kPlaybackPlan>), "i"(&PlaybackIncoming));
    __builtin_unreachable();
}

__attribute__((naked, noipa)) unsigned SFXObj_MomentStrm::CompletePlayback() {
    asm volatile(
        "mov %%fs:0,%%eax\n\tpush $-1\n\t.cfi_def_cfa_offset 8\n\t"
        "push $%c0\n\t.cfi_def_cfa_offset 12\n\t"
        "push %%eax\n\t.cfi_def_cfa_offset 16\n\t"
        "movb %c2,%%al\n\tmov %%esp,%%fs:0\n\tsub $20,%%esp\n\t.cfi_def_cfa_offset 36\n\t"
        "mov %%esp,%%edx\n\tpush %%eax\n\t.cfi_def_cfa_offset 40\n\t"
        "push %%edx\n\t.cfi_def_cfa_offset 44\n\t"
        "call %P1\n\tadd $8,%%esp\n\t.cfi_def_cfa_offset 36\n\t"
        "mov 20(%%esp),%%ecx\n\tmov %%ecx,%%fs:0\n\t"
        "add $32,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        :: "i"(&platform::NativeCleanupHandler<kCompletionPlan>), "i"(&CompletionIncoming),
           "i"(NFS_AT(bss_00914354)));
    __builtin_unreachable();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004f09c0, nfs::audio::SFXObj_MomentStrm::StartPlayback);
NFS_DIAGNOSTIC_CODE(0x004f09c0, nfs::audio::SFXObj_MomentStrm::StartPlayback);
NFS_BIND_CODE(0x004e8260, nfs::audio::SFXObj_MomentStrm::CompletePlayback);
NFS_DIAGNOSTIC_CODE(0x004e8260, nfs::audio::SFXObj_MomentStrm::CompletePlayback);
