#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/effects/sfxobj_speech.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* FindWithin_4b0870();
namespace {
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
using NotifyBoundary = unsigned NFS_THISCALL(void*, void*, unsigned, unsigned, unsigned);
using PositionBoundary = void NFS_THISCALL(void*, void*);
using RecordBoundary = void* NFS_THISCALL(void*);
using SpeechBoundary = unsigned char(int);
using LifecycleResult = unsigned long long;

struct DestructionFrame {
    unsigned savedEsi;
    SFXObj_Speech* volatile owner;
    volatile unsigned previous;
    unsigned handler;
    volatile int state;
};
struct NotifyPacket { volatile unsigned owner, first, code, last; };
static_assert(offsetof(DestructionFrame, owner) == 4);
static_assert(offsetof(DestructionFrame, previous) == 8);
static_assert(offsetof(DestructionFrame, state) == 16);

__attribute__((naked, noipa)) void UnwindBase() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(5198608) ::: "ecx");
    __builtin_unreachable();
}
__attribute__((naked, noipa)) void UnwindRoot() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(4893616) ::: "ecx");
    __builtin_unreachable();
}
constexpr platform::NativeCleanupStep kDestructionSteps[] = {{-1, &UnwindBase}, {-1, &UnwindRoot}};
constexpr platform::NativeCleanupPlan kDestructionPlan{kDestructionSteps};

class SpeechLifetime {
public:
    explicit SpeechLifetime(SFXObj_Speech* owner) : owner_(owner) {}

    void Initialize() const {
        Field<unsigned short>(owner_, 0x1c) = 0;
        Field<unsigned>(owner_, 0x18) = 0;
        Field<unsigned>(owner_, 0x14) = 0;
        Field<unsigned>(owner_, 0x0c) = 0;
        Field<unsigned>(owner_, 0x10) = 0;
        Field<unsigned>(owner_, 4) = 0;
        Field<unsigned char>(owner_, 8) = 0;
        Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
        Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
        Field<unsigned>(owner_, 0x24) = 0;
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_00899664, 0x13c);
        Field<unsigned>(owner_, 0x28) = 0;
        Field<unsigned>(owner_, 0x30) = 0;
        Field<unsigned>(owner_, 0x34) = 0;
        Field<unsigned>(owner_, 0x38) = 0;
        Field<unsigned char>(owner_, 0x40) = 0;
        Field<unsigned>(owner_, 0x44) = 0;
    }

    unsigned Register() const {
        void* const callback = Field<void*>(owner_, 0x10);
        if (callback != nullptr) Field<unsigned>(callback, 0x3c) = 1;
        void* const source = Field<void*>(owner_, 0x28);
        auto* const setPosition = Slot<PositionBoundary>(source, 0x38);
        setPosition(source, reinterpret_cast<char*>(owner_) + 0x30);
        return nfs::CodeAt<NotifyBoundary>(0x004b8f80)(
            Global<void*>(NFS_AT(bss_00911FA8)), owner_, 0, 1, 0);
    }

    LifecycleResult Retire(DestructionFrame& frame) const {
        frame.owner = owner_;
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_00899664, 0x13c);
        void* const world = Global<void*>(NFS_AT(bss_00911FA8));
        // Native pending arguments lie below the raw saves, outside this
        // helper's aligned stack. Keep their publication before each state.
        auto* const packet = reinterpret_cast<NotifyPacket*>(
            reinterpret_cast<unsigned>(&frame) - sizeof(NotifyPacket));
        packet->last = 0;
        packet->code = 1;
        packet->first = 0;
        packet->owner = 0;
        frame.state = 0;
        nfs::CodeAt<NotifyBoundary>(0x004b8f80)(world,
            reinterpret_cast<void*>(packet->owner), packet->first,
            packet->code, packet->last);
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_008983E8);
        packet->last = reinterpret_cast<unsigned>(owner_);
        frame.state = 1;
        const unsigned result = reinterpret_cast<unsigned>(
            ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(reinterpret_cast<void*>(packet->last)));
        const unsigned previous = frame.previous;
        Field<unsigned>(owner_, 0) = NFS_AT(soundObjectBaseDispatch);
        return (static_cast<LifecycleResult>(previous) << 32) | result;
    }
private:
    SFXObj_Speech* owner_;
};

class SpeechDucking {
public:
    explicit SpeechDucking(SFXObj_Speech* owner) : owner_(owner) {}

    unsigned Update() const {
        const bool cop = nfs::CodeAt<SpeechBoundary>(0x006ff320)(0xcc) != 0;
        void* block = Field<void*>(owner_, 0x0c);
        Field<unsigned>(block, 0x10) = cop ? 0x7fff : 0;
        const bool speaking = nfs::CodeAt<SpeechBoundary>(0x006ff2f0)(1) != 0;
        const unsigned ducking = speaking && !cop ? 0x7fff : 0;
        block = Field<void*>(owner_, 0x0c);
        Field<unsigned>(block, 0) = ducking;
        const unsigned tracking = Field<unsigned char>(owner_, 0x40);
        const unsigned idleResult = (ducking & ~0xffu) | tracking;
        if (tracking == 0) {
            block = Field<void*>(owner_, 0x0c);
            if (Field<unsigned>(block, 8) == 0) return idleResult;
            void* const zone = FindWithin_4b0870();
            Field<void*>(owner_, 0x44) = zone;
            if (zone == nullptr) return UseDefaultPosition();
            AcquireZonePosition(zone);
            Field<unsigned char>(owner_, 0x40) = 1;
            return reinterpret_cast<unsigned>(zone);
        }
        block = Field<void*>(owner_, 0x0c);
        if (Field<unsigned>(block, 8) == 0) {
            Field<unsigned char>(owner_, 0x40) = 0;
            Field<unsigned>(owner_, 0x44) = 0;
            return idleResult;
        }
        // This second native level read is independent of the first one.
        block = Field<void*>(owner_, 0x0c);
        const unsigned level = Field<unsigned>(block, 8);
        if (level == 0) return level;
        void* const current = FindWithin_4b0870();
        void* const held = Field<void*>(owner_, 0x44);
        if (held != current) return reinterpret_cast<unsigned>(current);
        return RefreshZonePosition(held);
    }
private:
    void AcquireZonePosition(void* zone) const {
        unsigned x;
        // Acquisition reads both x87 operands before the integer component;
        // its integer publication precedes the two rounding stores.
        asm volatile("flds 0x44(%2)\n\tflds 0x48(%2)\n\tmov 0x40(%2),%0\n\t"
                     "fxch %%st(1)\n\tmov %0,0x30(%1)\n\t"
                     "fstps 0x34(%1)\n\tfstps 0x38(%1)"
                     : "=&r"(x) : "r"(owner_), "r"(zone)
                     : "memory", "st", "st(1)");
    }
    unsigned UseDefaultPosition() const {
        unsigned x;
        const unsigned position = NFS_AT(bss_00914560);
        asm volatile("flds 4(%2)\n\tflds 8(%2)\n\tmov (%2),%0\n\t"
                     "fxch %%st(1)\n\tfstps 0x34(%1)\n\t"
                     "mov %0,0x30(%1)\n\tfstps 0x38(%1)"
                     : "=&r"(x) : "r"(owner_), "r"(position)
                     : "memory", "st", "st(1)");
        return x;
    }
    unsigned RefreshZonePosition(void* zone) const {
        unsigned x;
        asm volatile("flds 0x44(%2)\n\tmov 0x40(%2),%0\n\tflds 0x48(%2)\n\t"
                     "fxch %%st(1)\n\tfstps 0x34(%1)\n\t"
                     "mov %0,0x30(%1)\n\tfstps 0x38(%1)"
                     : "=&r"(x) : "r"(owner_), "r"(zone)
                     : "memory", "st", "st(1)");
        return x;
    }
    SFXObj_Speech* owner_;
};

__attribute__((noipa, force_align_arg_pointer)) LifecycleResult NFS_THISCALL
DestructionIncoming(SFXObj_Speech* owner, DestructionFrame* frame) {
    return SpeechLifetime(owner).Retire(*frame);
}
} // namespace

void* NFS_THISCALL SFXObj_Speech::Construct(void* owner) {
    SpeechLifetime(static_cast<SFXObj_Speech*>(owner)).Initialize();
    return owner;
}
__attribute__((naked, noipa)) void NFS_THISCALL SFXObj_Speech::Destroy(void*) {
    asm volatile(
        "push $-1\n\t.cfi_def_cfa_offset 8\n\tpush $%c0\n\t.cfi_def_cfa_offset 12\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_def_cfa_offset 16\n\t"
        "mov %%esp,%%fs:0\n\tpush %%ecx\n\t.cfi_def_cfa_offset 20\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 6,-24\n\t"
        "mov %%esp,%%eax\n\tsub $16,%%esp\n\t.cfi_def_cfa_offset 40\n\t"
        "push %%eax\n\t.cfi_def_cfa_offset 44\n\tcall %P1\n\t"
        ".cfi_def_cfa_offset 40\n\tadd $16,%%esp\n\t.cfi_def_cfa_offset 24\n\t"
        "mov %%edx,%%ecx\n\tpop %%esi\n\t.cfi_def_cfa_offset 20\n\t.cfi_restore 6\n\t"
        "mov %%ecx,%%fs:0\n\tadd $16,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        :: "i"(&platform::NativeCleanupHandler<kDestructionPlan>), "i"(&DestructionIncoming));
    __builtin_unreachable();
}
unsigned NFS_THISCALL SFXObj_Speech::Register(SFXObj_Speech* owner) {
    return SpeechLifetime(owner).Register();
}
int NFS_THISCALL SFXObj_Speech::SelectSlot(SFXObj_Speech*, void* value) {
    return value == nullptr ? 3 : -1;
}
void* NFS_THISCALL SFXObj_Speech::AttachSource(SFXObj_Speech* owner, void* source) {
    // Native ESI holds the incoming value across the virtual callback; the
    // callback may alias the original argument cell.
    void* heldSource = source;
    asm volatile("" : "+r"(heldSource) : : "memory");
    void* const record = Slot<RecordBoundary>(heldSource, 4)(heldSource);
    if ((Field<unsigned>(record, 0) & 0xfff0u) == 0x30)
        Field<void*>(owner, 0x28) = heldSource;
    return record;
}
unsigned NFS_THISCALL SFXObj_Speech::Update(SFXObj_Speech* owner, unsigned) {
    return SpeechDucking(owner).Update();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004f64a0, nfs::audio::SFXObj_Speech::Construct);
NFS_DIAGNOSTIC_CODE(0x004f64a0, nfs::audio::SFXObj_Speech::Construct);
NFS_BIND_CODE(0x004f6500, nfs::audio::SFXObj_Speech::Destroy);
NFS_DIAGNOSTIC_CODE(0x004f6500, nfs::audio::SFXObj_Speech::Destroy);
NFS_BIND_CODE(0x004ddb60, nfs::audio::SFXObj_Speech::Register);
NFS_DIAGNOSTIC_CODE(0x004ddb60, nfs::audio::SFXObj_Speech::Register);
NFS_BIND_CODE(0x004ddbb0, nfs::audio::SFXObj_Speech::SelectSlot);
NFS_DIAGNOSTIC_CODE(0x004ddbb0, nfs::audio::SFXObj_Speech::SelectSlot);
NFS_BIND_CODE(0x004ddbd0, nfs::audio::SFXObj_Speech::AttachSource);
NFS_DIAGNOSTIC_CODE(0x004ddbd0, nfs::audio::SFXObj_Speech::AttachSource);
NFS_BIND_CODE(0x004ddc00, nfs::audio::SFXObj_Speech::Update);
NFS_DIAGNOSTIC_CODE(0x004ddc00, nfs::audio::SFXObj_Speech::Update);
