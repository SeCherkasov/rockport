#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/state/listener_vectors.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/race/status/race_publication.h"
#include "game/audio/streams/sfxobj_momentstrm.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle*);
}
namespace nfs::audio {
void* Slot_6ff2d0(int);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
using Handle = nfs::attrib::CollectionHandle;
using BindBoundary = Handle* NFS_THISCALL(Handle*, unsigned, unsigned, void*);
using ValueBoundary = void* NFS_THISCALL(Handle*, unsigned, unsigned);
using DefaultBoundary = void*(int);
using BusyBoundary = unsigned NFS_THISCALL(void*);

// Physical EAX from an accepted void provider, without manufacturing its
// upper bytes. The policy changes AL only after the release has completed.
__attribute__((naked, noipa)) unsigned NFS_THISCALL ReleaseResult(Handle*) {
    asm volatile("jmp %P0" :: "i"(&nfs::attrib::HandleRelease));
    __builtin_unreachable();
}

// This is the native frame, including the incoming cells above its return
// address. The FS registration stays at the same position relative to the
// two handles, so the native unwind actions keep their EBP-relative homes.
struct OfferFrame {
    unsigned savedRegisters[3];
    Handle offered;
    Handle held;
    unsigned previous;
    unsigned handler;
    volatile int state;
    unsigned returnAddress;
    volatile unsigned name;
    volatile unsigned mode;
    volatile unsigned weight;
    unsigned char Mode() const {
        return *reinterpret_cast<const volatile unsigned char*>(&mode);
    }
};
static_assert(sizeof(Handle) == 0x14);
static_assert(offsetof(OfferFrame, offered) == 0x0c);
static_assert(offsetof(OfferFrame, held) == 0x20);
static_assert(offsetof(OfferFrame, previous) == 0x34);
static_assert(offsetof(OfferFrame, state) == 0x3c);
static_assert(offsetof(OfferFrame, name) == 0x44);
static_assert(offsetof(OfferFrame, weight) == 0x4c);

__attribute__((naked, noipa)) void UnwindOffered() {
    asm volatile("lea -0x34(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(5100064)
                 ::: "ecx");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void UnwindHeld() {
    asm volatile("lea -0x20(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(5100064)
                 ::: "ecx");
    __builtin_unreachable();
}
constexpr platform::NativeCleanupStep kUnwindSteps[] = {{-1, &UnwindOffered}, {0, &UnwindHeld}};
constexpr platform::NativeCleanupPlan kOfferPlan{kUnwindSteps};

// Comparisons consume their memory operands at native precision and leave
// no x87 temporaries behind. Use the original parity test of AH & 5.
bool OrderedLess(unsigned short status) {
    return ((status & 0x100) != 0) != ((status & 0x400) != 0);
}
unsigned short CountdownStatus() {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %0"
        : "=a"(status)
        : "m"(Global<float>(NFS_AT(bss_00914358))),
          "m"(Global<float>(NFS_AT(sharedFloatZero)))
        : "st", "memory");
    return status;
}
unsigned short DistanceStatus(const volatile ListenerPlanarPosition& position, void* row,
                              const volatile unsigned& weight) {
    unsigned short status;
    asm volatile(
        "flds %1\n\tfsubs %2\n\tfabs\n\t"
        "flds %3\n\tfadds %4\n\tfabs\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfcomps %5\n\tfnstsw %0\n\t"
        "fstp %%st(0)\n\tfstp %%st(0)"
        : "=a"(status)
        : "m"(position.x),
          "m"(Field<float>(row, 8)),
          "m"(position.y),
          "m"(Field<float>(row, 0)), "m"(weight)
        : "st", "st(1)", "st(2)", "st(3)", "memory");
    return status;
}
unsigned short GapStatus(const unsigned& pointWord, void* row, unsigned offset) {
    unsigned short status;
    asm volatile("flds %1\n\tfsubs %2\n\tfabs\n\tfcomps %3\n\tfnstsw %0"
        : "=a"(status)
        : "m"(pointWord), "m"(Field<float>(row, offset)),
          "m"(Global<float>(NFS_AT(earlySharedFloatTwentyFive)))
        : "st", "memory");
    return status;
}

class MomentPolicy final {
public:
    explicit MomentPolicy(SFXObj_MomentStrm* stream) : stream_(stream) {}
    bool RetriggerBlocked(unsigned playing, unsigned name, unsigned short& status) const {
        if (playing != name) return false;
        status = CountdownStatus();
        return (status & 0x4100) == 0 && playing != 0x5aefc6a8 && playing != 0xa80f0e08;
    }
    bool NearerPair(OfferFrame& frame, unsigned playing, unsigned short& status) const {
        if (playing == 0 || Global<unsigned char>(NFS_AT(bss_00914354)) == 0) return false;
        void* const row = Field<void*>(stream_, 0x584);
        if (row == nullptr || frame.Mode() == 0) return false;
        const int count = Global<int>(NFS_AT(data_008EF998));
        for (int index = 0; index < count; ++index) {
            status = DistanceStatus(ListenerCarPlanarPositions()[index], row, frame.weight);
            if (OrderedLess(status)) return true;
        }
        return false;
    }
    static bool WorldAllows(unsigned& result) {
        void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        result = reinterpret_cast<unsigned>(world);
        return world != nullptr &&
            (Field<void*>(world, 0x1968) == nullptr || Field<unsigned char>(world, 0x198a) != 0);
    }
    static bool SpeechAllows(unsigned& result) {
        void* const context = Slot_6ff2d0(0);
        if (Field<int>(context, 0x84) == 5) return true;
        void* const channel = Field<void*>(context, 0x2c);
        result = nfs::CodeAt<BusyBoundary>(0x004b21b0u)(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(channel) + 4));
        return static_cast<unsigned char>(result) == 0;
    }
private:
    SFXObj_MomentStrm* const stream_;
};

class OfferedMoment final {
public:
    static unsigned char Rank(Handle& handle) {
        return Field<unsigned char>(Field<void*>(&handle, 8), 0x0c);
    }
    static void Bind(Handle& handle, unsigned name) {
        nfs::CodeAt<BindBoundary>(0x004e6b40u)(&handle, name, 0, nullptr);
    }
    static bool CanInterrupt(Handle& offered) {
        void* value = nfs::CodeAt<ValueBoundary>(0x00454810u)(&offered, 0xb34fc11d, 0);
        if (value == nullptr) value = nfs::CodeAt<DefaultBoundary>(0x006269b0u)(1);
        return Field<unsigned char>(value, 0) != 0;
    }
    static unsigned Finish(OfferFrame& frame, bool accepted) {
        frame.state = -1;
        const unsigned result = ReleaseResult(&frame.offered);
        return (result & ~0xffu) | unsigned(accepted);
    }
};

__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL OfferIncoming(SFXObj_MomentStrm* stream, OfferFrame* frame) {
    const unsigned incomingEaxHigh = Field<unsigned>(frame, 0x34) & 0xffff0000u;
    const unsigned name = frame->name;
    const unsigned playing = Field<unsigned>(stream, 0x580);
    const MomentPolicy policy(stream);
    unsigned short status;
    if (policy.RetriggerBlocked(playing, name, status) || policy.NearerPair(*frame, playing, status)) {
        return incomingEaxHigh | (unsigned(status) & 0xff00u);
    }
    unsigned result;
    if (!MomentPolicy::WorldAllows(result) || !MomentPolicy::SpeechAllows(result)) return result & ~0xffu;
    OfferedMoment::Bind(frame->offered, name);
    const unsigned char rank = OfferedMoment::Rank(frame->offered);
    const unsigned standing = Field<unsigned>(stream, 0x580);
    frame->state = 0;
    if (standing == 0) return OfferedMoment::Finish(*frame, true);
    if (frame->Mode() != 0 && !OfferedMoment::CanInterrupt(frame->offered)) {
        return OfferedMoment::Finish(*frame, false);
    }
    // Interrupt lookup can change the currently playing moment.
    OfferedMoment::Bind(frame->held, Field<unsigned>(stream, 0x580));
    const unsigned char heldRank = OfferedMoment::Rank(frame->held);
    *reinterpret_cast<volatile unsigned char*>(&frame->state) = 0;
    const bool accepted = static_cast<signed char>(heldRank) <= static_cast<signed char>(rank);
    ReleaseResult(&frame->held);
    return OfferedMoment::Finish(*frame, accepted);
}

// ReceiveMoment needs the physical EAX too; ShouldPlay's public contract is
// AL, while the raw entry passes the remaining bytes through unchanged.
__attribute__((naked, noipa)) unsigned NFS_THISCALL
OfferResult(SFXObj_MomentStrm*, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" :: "i"(&SFXObj_MomentStrm::ShouldPlay));
    __builtin_unreachable();
}

using PointWords = MomentPointWords;
class MomentMessage final {
public:
    explicit MomentMessage(void* message) : message_(message) {}
    unsigned Name() const { return Field<unsigned>(message_, 0x44); }
    unsigned Context() const { return Field<unsigned>(message_, 0x40); }
    PointWords Point() const {
        PointWords point;
        for (unsigned i = 0; i != 4; ++i) point.words[i] = Field<unsigned>(message_, 0x10 + i * 4);
        return point;
    }
private:
    void* const message_;
};
class MomentPair final {
public:
    explicit MomentPair(SFXObj_MomentStrm* stream) : stream_(stream) {}
    bool Matches(unsigned name) const {
        if (Global<unsigned char>(NFS_AT(bss_00914354)) == 0) return false;
        const unsigned playing = Field<unsigned>(stream_, 0x580);
        return playing != 0 && playing == name;
    }
    void Clear() const {
        Global<unsigned char>(NFS_AT(bss_00914354)) = 0;
        Field<unsigned>(stream_, 0x584) = 0;
    }
    unsigned ResolveUnpause(PointWords point, unsigned name, unsigned& result) const {
        const int count = Field<int>(stream_, 0x3c);
        result = unsigned(count);
        if (count <= 0) return name;
        void* row = Field<void*>(stream_, 0x34);
        for (int left = count; left != 0; --left) {
            unsigned short status = GapStatus(point.words[0], row, 0);
            result = (result & 0xffff0000u) | status;
            if (OrderedLess(status)) {
                status = GapStatus(point.words[2], row, 8);
                result = (result & 0xffff0000u) | status;
                if (OrderedLess(status)) name = Field<unsigned>(row, 0x10);
            }
            row = reinterpret_cast<void*>(reinterpret_cast<unsigned>(row) + 0x14u);
        }
        return name; // The last matching row owns the selected name.
    }
private:
    SFXObj_MomentStrm* const stream_;
};
} // namespace

__attribute__((naked)) unsigned char NFS_THISCALL
SFXObj_MomentStrm::ShouldPlay(SFXObj_MomentStrm*, unsigned, unsigned, float) {
    asm volatile(
        "mov %%fs:0,%%eax\n\tpush $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $%c0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "sub $40,%%esp\n\t.cfi_adjust_cfa_offset 40\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-60\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-64\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-68\n\t"
        "mov %%esp,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P1\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "mov 40(%%esp),%%ecx\n\tmov %%ecx,%%fs:0\n\t"
        "add $52,%%esp\n\t.cfi_adjust_cfa_offset -52\n\tret $12"
        :: "i"(&platform::NativeCleanupHandler<kOfferPlan>), "i"(&OfferIncoming));
    __builtin_unreachable();
}

__attribute__((force_align_arg_pointer)) unsigned NFS_THISCALL
SFXObj_MomentStrm::ReceiveMoment(SFXObj_MomentStrm* stream, void* message) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0) return 0;
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) == 0) return 0;
    const MomentMessage incoming(message);
    unsigned name = incoming.Name();
    const unsigned unpause = nfs::HashString(reinterpret_cast<const char*>(NFS_AT(rdata_008991C0, 4)));
    const MomentPair pair(stream);
    unsigned result;
    if (name == unpause) {
        name = pair.ResolveUnpause(incoming.Point(), name, result);
        if (name == unpause) return result;
    }
    if (pair.Matches(name)) {
        pair.Clear();
        return SFXObj_MomentStrm::CompletePlayback();
    }
    result = OfferResult(stream, name, 0, 0u);
    if (static_cast<unsigned char>(result) == 0) return result;
    const PointWords point = incoming.Point(); // Re-read after arbitration.
    result = SFXObj_MomentStrm::StartPlayback(stream, point, name);
    Field<unsigned>(stream, 0x58c) = name == 0x0d6d4198 || name == 0xa6e3ef3e ? incoming.Context() : 0;
    pair.Clear();
    return result;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004e8070, nfs::audio::SFXObj_MomentStrm::ShouldPlay);
NFS_DIAGNOSTIC_CODE(0x004e8070, nfs::audio::SFXObj_MomentStrm::ShouldPlay);
NFS_BIND_CODE(0x004f0ba0, nfs::audio::SFXObj_MomentStrm::ReceiveMoment);
NFS_DIAGNOSTIC_CODE(0x004f0ba0, nfs::audio::SFXObj_MomentStrm::ReceiveMoment);
