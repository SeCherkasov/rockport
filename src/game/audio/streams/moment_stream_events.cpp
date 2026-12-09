#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/audio/original_data/misc_sound_name.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/banks/aems_manager.h"
#include "game/math/vectors/vector_constants.h"
#include "game/audio/streams/sfxobj_momentstrm.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/streams/world_streaming_state.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "game/message/events/hermes_handler.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::audio {
void* NFS_STDCALL Lookup_4aeaa0(unsigned);
unsigned NFS_THISCALL ModeGate_4e7470(void*);
void* Slot_6ff2d0(int);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using PostBoundary = unsigned(unsigned, unsigned, unsigned, unsigned);
using DeallocateBoundary = void NFS_THISCALL(void*, void*, unsigned);
using NotifyBoundary = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);
using DestroyArrayBoundary = void NFS_THISCALL(void*);
// Raw helpers return the native result in EAX and the held FS link in EDX.
using LifecycleResult = unsigned long long;

struct ConstructionFrame {
    unsigned savedRegisters[3];
    unsigned work[3];
    SFXObj_MomentStrm* volatile owner;
    volatile unsigned callStack;
    unsigned reserved;
    volatile unsigned previous;
    unsigned handler;
    volatile int state;
};
struct DestructionFrame {
    unsigned savedRegisters[3];
    SFXObj_MomentStrm* volatile owner;
    volatile unsigned previous;
    unsigned handler;
    volatile int state;
};
struct SubscriptionPacket {
    volatile unsigned owner, callback, target, sender;
};
struct BreakerFrame {
    unsigned savedRegisters[3];
    unsigned char soundMessage[0x14];
    camera::GamePlayMomentMessage momentMessage;
    unsigned returnAddress;
    void* volatile event;
};
static_assert(offsetof(ConstructionFrame, owner) == 0x18);
static_assert(offsetof(ConstructionFrame, previous) == 0x24);
static_assert(offsetof(ConstructionFrame, state) == 0x2c);
static_assert(offsetof(DestructionFrame, owner) == 0x0c);
static_assert(offsetof(DestructionFrame, state) == 0x18);
static_assert(offsetof(BreakerFrame, soundMessage) == 0x0c);
static_assert(offsetof(BreakerFrame, momentMessage) == 0x20);
static_assert(offsetof(BreakerFrame, returnAddress) == 0x68);
static_assert(offsetof(BreakerFrame, event) == 0x6c);

// The compiler's cleanup actions use the registration frame's native EBP,
// independently of the C++ helper's aligned stack.
__attribute__((naked, noipa)) void UnwindConstruction() {
    asm volatile("mov -0x18(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(5198608) ::: "ecx");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void UnwindBase() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(5198608) ::: "ecx");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void UnwindRows() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tadd $0x30,%%ecx\n\tjmp "
                 NFS_ASM_CODE(5194848) ::: "ecx");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void UnwindRoot() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(4893616) ::: "ecx");
    __builtin_unreachable();
}
constexpr platform::NativeCleanupStep kConstructionSteps[] = {{-1, &UnwindConstruction}};
constexpr platform::NativeCleanupPlan kConstructionPlan{kConstructionSteps};
constexpr platform::NativeCleanupStep kDestructionSteps[] = {
    {-1, &UnwindBase}, {0, &UnwindRows}, {-1, &UnwindRoot}};
constexpr platform::NativeCleanupPlan kDestructionPlan{kDestructionSteps};

class MomentSubscriptions {
public:
    explicit MomentSubscriptions(SFXObj_MomentStrm* owner) : owner_(owner) {}

    void InitializeBase(ConstructionFrame& frame) const {
        Field<unsigned short>(owner_, 0x1c) = 0;
        Field<unsigned>(owner_, 0x18) = 0;
        Field<unsigned>(owner_, 0x14) = 0;
        Field<unsigned>(owner_, 0x0c) = 0;
        Field<unsigned>(owner_, 0x10) = 0;
        Field<unsigned>(owner_, 4) = 0;
        Field<unsigned char>(owner_, 8) = 0;
        Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
        Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
        frame.owner = owner_;
        Field<unsigned>(owner_, 0x24) = 0;
    }

    unsigned Subscribe(ConstructionFrame& frame) const {
        // The two pending packet cells below the raw saves remain available
        // throughout both hashes/posts, including the native saved-ESP home.
        auto* packet = reinterpret_cast<SubscriptionPacket*>(
            reinterpret_cast<unsigned>(&frame) - sizeof(SubscriptionPacket));
        packet->sender = 0;
        frame.callStack = reinterpret_cast<unsigned>(&packet->target);
        frame.state = 0;
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_00899664, 0x3c0);
        const unsigned moment = nfs::HashString(
            reinterpret_cast<const char*>(NFS_AT(momentStreamEventToken)));
        packet->callback = reinterpret_cast<unsigned>(&SFXObj_MomentStrm::ReceiveMoment);
        packet->owner = reinterpret_cast<unsigned>(owner_);
        packet->target = moment;
        const unsigned first = nfs::CodeAt<PostBoundary>(0x004eb2a0)(
            packet->owner, packet->callback, packet->target, packet->sender);

        packet->sender = 0;
        frame.callStack = reinterpret_cast<unsigned>(&packet->target);
        Field<unsigned>(owner_, 0x28) = first;
        const unsigned breaker = nfs::HashString(
            reinterpret_cast<const char*>(NFS_AT(rdata_00896DEC)));
        packet->callback = reinterpret_cast<unsigned>(&SFXObj_MomentStrm::ReceiveBreaker);
        packet->owner = reinterpret_cast<unsigned>(owner_);
        packet->target = breaker;
        const unsigned second = nfs::CodeAt<PostBoundary>(0x004eb330)(
            packet->owner, packet->callback, packet->target, packet->sender);
        const unsigned previous = frame.previous;
        Field<unsigned>(owner_, 0x2c) = second;
        return previous;
    }

    void InitializePlayback() const {
        Field<unsigned>(owner_, 0x34) = 0;
        Field<unsigned>(owner_, 0x38) = 0;
        Field<unsigned>(owner_, 0x3c) = 0;
        Field<unsigned>(owner_, 0x30) = ::nfs::audio::kMomentStreamArrayDispatch.Address();
        Field<unsigned>(owner_, 0x540) = 0;
        Field<unsigned>(owner_, 0x544) = 3;
        Field<unsigned>(owner_, 0x550) = 0;
        Field<unsigned>(owner_, 0x554) = 0;
        Field<unsigned>(owner_, 0x558) = 0;
        Field<unsigned>(owner_, 0x560) = 0;
        Field<unsigned>(owner_, 0x564) = 0;
        Field<unsigned>(owner_, 0x568) = 0;
        Field<unsigned>(owner_, 0x570) = 0;
        Field<unsigned>(owner_, 0x574) = 0;
        Field<unsigned>(owner_, 0x578) = 0;
        Field<unsigned>(owner_, 0x580) = 0;
        Field<unsigned char>(owner_, 0x588) = 0;
        Field<unsigned>(owner_, 0x584) = 0;
        Global<unsigned char>(NFS_AT(bss_00914354)) = 0;
        Global<SFXObj_MomentStrm*>(NFS_AT(bss_0091435C)) = owner_;
        Field<unsigned>(owner_, 0x58c) = 0;
        Field<unsigned char>(owner_, 0x590) = 0;
    }

    void Unsubscribe(DestructionFrame& frame) const {
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_00899664, 0x3c0);
        Global<unsigned>(NFS_AT(bss_0091435C)) = 0;
        unsigned hook = Field<unsigned>(owner_, 0x28);
        frame.state = 1;
        if (hook != 0) nfs::message::Unsubscribe(hook);
        hook = Field<unsigned>(owner_, 0x2c); // Reload after the first callback.
        if (hook != 0) nfs::message::Unsubscribe(hook);
    }

    void ReleaseRows() const {
        void* const rows = reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner_) + 0x30);
        if (Field<int>(rows, 0x0c) > 0) Field<unsigned>(rows, 0x0c) = 0;
        void* const elements = reinterpret_cast<void*>(Field<unsigned>(rows, 4));
        if (elements != nullptr) {
            const unsigned capacity = Field<unsigned>(rows, 8);
            void* const table = reinterpret_cast<void*>(Field<unsigned>(rows, 0));
            auto* deallocate = reinterpret_cast<DeallocateBoundary*>(Field<unsigned>(table, 8));
            deallocate(rows, elements, capacity);
            Field<unsigned>(rows, 4) = 0;
            Field<unsigned>(rows, 8) = 0;
            Field<unsigned>(rows, 0x0c) = 0;
        }
    }

    LifecycleResult Retire(DestructionFrame& frame) const {
        nfs::CodeAt<NotifyBoundary>(0x004b8f80)(
            Global<void*>(NFS_AT(bss_00911FA8)), 0, 0, 6, 0);
        *reinterpret_cast<volatile unsigned char*>(&frame.state) = 0;
        nfs::CodeAt<DestroyArrayBoundary>(0x004f4460)(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner_) + 0x30));
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_008983E8);
        frame.state = 2;
        const unsigned result = reinterpret_cast<unsigned>(
            ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(owner_));
        const unsigned previous = frame.previous;
        Field<unsigned>(owner_, 0) = NFS_AT(soundObjectBaseDispatch);
        return (static_cast<LifecycleResult>(previous) << 32) | result;
    }
private:
    SFXObj_MomentStrm* owner_;
};

// Preserve the native ECX world input at this accepted stdcall boundary.
__attribute__((naked, noipa)) void* NFS_THISCALL LookupObject(void*, unsigned) {
    asm volatile("jmp %P0" :: "i"(&Lookup_4aeaa0));
    __builtin_unreachable();
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL DeliverResult(void*) {
    asm volatile("jmp %P0" :: "i"(&nfs::frontend::Hermes_Message_Deliver));
    __builtin_unreachable();
}
using Quad = MomentPointWords;
using BuildSoundBoundary = void* NFS_THISCALL(void*, unsigned);

class BreakerMessages {
public:
    explicit BreakerMessages(BreakerFrame& frame) : frame_(frame) {}

    void Begin(unsigned mode) const {
        if (WorldStreamingState::IsActiveFor(nullptr) != 0) return;
        const unsigned target = nfs::HashString(
            reinterpret_cast<const char*>(NFS_AT(momentStreamEventToken)));
        Quad seed;
        seed.words[3] = ::nfs::math::vectorConstants.zeroWords[3];
        seed.words[2] = ::nfs::math::vectorConstants.zeroWords[2];
        seed.words[1] = ::nfs::math::vectorConstants.zeroWords[1];
        const unsigned kind = mode == 1 ? 0x2df96f7d : 0x14d32c41;
        seed.words[0] = ::nfs::math::vectorConstants.zeroWords[0];
        auto* const message = frame_.momentMessage.ConstructFromQuads(
            seed.words, seed.words, seed.words, 0, kind);
        message->subject = target;
        DeliverResult(message);
    }

    void Stop(SFXObj_MomentStrm* owner) const {
        const unsigned held = Field<unsigned>(owner, 0x580);
        if (held != 0x14d32c41 && held != 0x2df96f7d) return;
        void* const module = Slot_6ff2d0(0);
        auto* channel = reinterpret_cast<SoundStreamBuffer*>(Field<unsigned>(module, 0x2c) + 4);
        channel->Stop();
    }

    unsigned SendSound(unsigned flag) const {
        const unsigned target = nfs::HashString(
            reinterpret_cast<const char*>(NFS_AT(miscSoundName)));
        void* const message = nfs::CodeAt<BuildSoundBoundary>(0x00469da0)(frame_.soundMessage, flag);
        Field<unsigned>(message, 4) = target;
        return DeliverResult(message);
    }
private:
    BreakerFrame& frame_;
};

__attribute__((noipa, force_align_arg_pointer)) LifecycleResult NFS_THISCALL
ConstructionIncoming(void* self, ConstructionFrame* frame) {
    auto* const owner = static_cast<SFXObj_MomentStrm*>(self);
    const MomentSubscriptions subscriptions(owner);
    subscriptions.InitializeBase(*frame);
    const unsigned previous = subscriptions.Subscribe(*frame);
    subscriptions.InitializePlayback();
    return (static_cast<LifecycleResult>(previous) << 32) |
           reinterpret_cast<unsigned>(owner);
}
__attribute__((noipa, force_align_arg_pointer)) LifecycleResult NFS_THISCALL
DestructionIncoming(void* self, DestructionFrame* frame) {
    const MomentSubscriptions subscriptions(static_cast<SFXObj_MomentStrm*>(self));
    subscriptions.Unsubscribe(*frame);
    subscriptions.ReleaseRows();
    return subscriptions.Retire(*frame);
}
__attribute__((noipa, force_align_arg_pointer)) unsigned NFS_THISCALL
BreakerIncoming(SFXObj_MomentStrm* owner, BreakerFrame* frame) {
    void* const object = LookupObject(Global<void*>(NFS_AT(bss_00911FA8)), 0x40010010);
    const unsigned mode = ModeGate_4e7470(object);
    const BreakerMessages messages(*frame);
    if (Field<unsigned char>(frame->event, 0x10) != 0) {
        messages.Begin(mode);
        return messages.SendSound(3);
    }
    messages.Stop(owner);
    return messages.SendSound(4);
}
} // namespace

__attribute__((naked, noipa)) void* NFS_THISCALL SFXObj_MomentStrm::Construct(void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "push $-1\n\tpush $%c0\n\tmov %%fs:0,%%eax\n\tpush %%eax\n\t"
        "mov %%esp,%%fs:0\n\tsub $24,%%esp\n\tpush %%ebx\n\t"
        ".cfi_escape 0x10,3,8,0x75,0,0x09,0xf0,0x1a,0x11,0x58,0x22\n\t"
        "push %%esi\n\t"
        ".cfi_escape 0x10,6,8,0x75,0,0x09,0xf0,0x1a,0x11,0x54,0x22\n\t"
        "push %%edi\n\t"
        ".cfi_escape 0x10,7,8,0x75,0,0x09,0xf0,0x1a,0x11,0x50,0x22\n\t"
        "mov %%esp,%%eax\n\tsub $16,%%esp\n\tpush %%eax\n\tcall %P1\n\tadd $16,%%esp\n\t"
        "mov %%edx,%%ecx\n\tpop %%edi\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tmov %%ecx,%%fs:0\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        :: "i"(&platform::NativeCleanupHandler<kConstructionPlan>), "i"(&ConstructionIncoming));
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void NFS_THISCALL SFXObj_MomentStrm::Destroy(void*) {
    asm volatile(
        "push $-1\n\t.cfi_def_cfa_offset 8\n\tpush $%c0\n\t.cfi_def_cfa_offset 12\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_def_cfa_offset 16\n\t"
        "mov %%esp,%%fs:0\n\tpush %%ecx\n\t.cfi_def_cfa_offset 20\n\t"
        "push %%ebx\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 3,-24\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 28\n\t.cfi_offset 6,-28\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 32\n\t.cfi_offset 7,-32\n\t"
        "mov %%esp,%%eax\n\tpush %%eax\n\t.cfi_def_cfa_offset 36\n\tcall %P1\n\t"
        ".cfi_def_cfa_offset 32\n\tmov %%edx,%%ecx\n\t"
        "pop %%edi\n\t.cfi_def_cfa_offset 28\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_def_cfa_offset 24\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_def_cfa_offset 20\n\t.cfi_restore 3\n\t"
        "mov %%ecx,%%fs:0\n\tadd $16,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        :: "i"(&platform::NativeCleanupHandler<kDestructionPlan>), "i"(&DestructionIncoming));
    __builtin_unreachable();
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL SFXObj_MomentStrm::ReceiveBreaker(
    SFXObj_MomentStrm*, void*) {
    asm volatile(
        "sub $0x5c,%%esp\n\t.cfi_def_cfa_offset 96\n\t"
        "push %%ebx\n\t.cfi_def_cfa_offset 100\n\t.cfi_offset 3,-100\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 104\n\t.cfi_offset 6,-104\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 108\n\t.cfi_offset 7,-108\n\t"
        "mov %%esp,%%eax\n\tpush %%eax\n\t.cfi_def_cfa_offset 112\n\tcall %P0\n\t"
        ".cfi_def_cfa_offset 108\n\tpop %%edi\n\t.cfi_def_cfa_offset 104\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_def_cfa_offset 100\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_def_cfa_offset 96\n\t.cfi_restore 3\n\t"
        "add $0x5c,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $4"
        :: "i"(&BreakerIncoming));
    __builtin_unreachable();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004f72a0, nfs::audio::SFXObj_MomentStrm::Construct);
NFS_DIAGNOSTIC_CODE(0x004f72a0, nfs::audio::SFXObj_MomentStrm::Construct);
NFS_BIND_CODE(0x004f73e0, nfs::audio::SFXObj_MomentStrm::Destroy);
NFS_DIAGNOSTIC_CODE(0x004f73e0, nfs::audio::SFXObj_MomentStrm::Destroy);
NFS_BIND_CODE(0x004f0fb0, nfs::audio::SFXObj_MomentStrm::ReceiveBreaker);
NFS_DIAGNOSTIC_CODE(0x004f0fb0, nfs::audio::SFXObj_MomentStrm::ReceiveBreaker);
