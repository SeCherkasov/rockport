#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/effects/sfxobj_woosh.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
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
using DeleteBoundary = unsigned NFS_THISCALL(void*, unsigned);
using FinishedBoundary = unsigned NFS_THISCALL(void*);
using LifecycleResult = unsigned long long;
struct DestructionFrame {
    unsigned savedEsi;
    SFXObj_Woosh* volatile owner;
    volatile unsigned previous;
    unsigned handler;
    volatile int state;
};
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
// 0x0086D7D0 dispatches state 0 to the base and state 1 to the root.
constexpr platform::NativeCleanupStep kDestructionSteps[] = {
    {-1, &UnwindBase}, {-1, &UnwindRoot},
};
constexpr platform::NativeCleanupPlan kDestructionPlan{kDestructionSteps};

class WooshLifetime {
public:
    explicit WooshLifetime(SFXObj_Woosh* owner) : owner_(owner) {}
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
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_00899664, 0xd4);
        Field<unsigned>(owner_, 0x30) = 0x7fff;
        Field<unsigned>(owner_, 0x34) = 0x1000;
        Field<unsigned>(owner_, 0x2c) = 0;
        Field<unsigned>(owner_, 0x38) = 0;
        Field<unsigned>(owner_, 0x3c) = 0;
        Field<unsigned>(owner_, 0x40) = 0;
        Field<unsigned>(owner_, 0x48) = 0;
        Field<unsigned>(owner_, 0x28) = 0;
        Field<unsigned>(owner_, 0x44) = 0;
    }
    LifecycleResult Retire(DestructionFrame& frame) const {
        frame.owner = owner_;
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_00899664, 0xd4);
        void* const wrapper = Field<void*>(owner_, 0x44);
        frame.state = 0;
        auto& argument = *reinterpret_cast<volatile unsigned*>(
            reinterpret_cast<unsigned>(&frame) - 4);
        if (wrapper != nullptr) {
            auto* const destroy = Slot<DeleteBoundary>(wrapper, 0);
            argument = 1;
            destroy(wrapper, argument);
        }
        Field<unsigned>(owner_, 0x44) = 0;
        Field<unsigned>(owner_, 0) = NFS_AT(rdata_008983E8);
        argument = reinterpret_cast<unsigned>(owner_);
        frame.state = 1;
        const unsigned result = reinterpret_cast<unsigned>(
            ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(reinterpret_cast<void*>(argument)));
        const unsigned previous = frame.previous;
        Field<unsigned>(owner_, 0) = NFS_AT(soundObjectBaseDispatch);
        return (static_cast<LifecycleResult>(previous) << 32) | result;
    }
    unsigned ReleaseFinished() const {
        void* const initialSource = Field<void*>(owner_, 0x48);
        const unsigned sourceWord = reinterpret_cast<unsigned>(initialSource);
        if (Field<unsigned char>(initialSource, 0x38) == 0) return sourceWord;
        void* const wrapper = Field<void*>(owner_, 0x44);
        if (wrapper == nullptr) return sourceWord;
        const unsigned playing = Field<unsigned char>(wrapper, 0x20);
        if (playing != 0) return (sourceWord & ~0xffu) | playing;
        Slot<DeleteBoundary>(wrapper, 0)(wrapper, 1);
        void* const source = Field<void*>(owner_, 0x48);
        Field<unsigned>(owner_, 0x44) = 0;
        return Slot<FinishedBoundary>(source, 0x1c)(source);
    }
private:
    SFXObj_Woosh* owner_;
};
__attribute__((noipa, force_align_arg_pointer)) LifecycleResult NFS_THISCALL
DestructionIncoming(SFXObj_Woosh* owner, DestructionFrame* frame) {
    return WooshLifetime(owner).Retire(*frame);
}
} // namespace
void* NFS_THISCALL SFXObj_Woosh::Construct(void* owner) {
    WooshLifetime(static_cast<SFXObj_Woosh*>(owner)).Initialize();
    return owner;
}
__attribute__((naked, noipa)) void NFS_THISCALL SFXObj_Woosh::Destroy(void*) {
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
unsigned NFS_THISCALL SFXObj_Woosh::Update(SFXObj_Woosh* owner, unsigned) {
    return WooshLifetime(owner).ReleaseFinished();
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004f6320, nfs::audio::SFXObj_Woosh::Construct);
NFS_DIAGNOSTIC_CODE(0x004f6320, nfs::audio::SFXObj_Woosh::Construct);
NFS_BIND_CODE(0x004f6380, nfs::audio::SFXObj_Woosh::Destroy);
NFS_DIAGNOSTIC_CODE(0x004f6380, nfs::audio::SFXObj_Woosh::Destroy);
NFS_BIND_CODE(0x004dd980, nfs::audio::SFXObj_Woosh::Update);
NFS_DIAGNOSTIC_CODE(0x004dd980, nfs::audio::SFXObj_Woosh::Update);
