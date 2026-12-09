#include "game/memory/runtime_memory.h"
#include "game/audio/music/pursuit_state_envelope.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/legacy/cpathline.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Word = PursuitStateEnvelope::Word;
typedef float AliasFloat __attribute__((may_alias));

volatile Word& WordAt(void* object, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        static_cast<unsigned char*>(object) + offset);
}
volatile AliasFloat& FloatAt(void* object, unsigned offset) {
    return *reinterpret_cast<volatile AliasFloat*>(
        static_cast<unsigned char*>(object) + offset);
}
void* CurrentWorld() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
}

struct ConstructionCredit {
    void* block = nullptr;
    void* result = nullptr;
    volatile bool armed = false;
};
void ReleaseConstruction(void* payload) {
    auto& credit = *static_cast<ConstructionCredit*>(payload);
    if (credit.armed) {
        // Both unwind actions release the same runtime allocation. Their
        // unread source-name and zero metadata are discarded.
        ::nfs::memory::runtime::Release(credit.block);
    }
}
void ConstructPath(void* payload) {
    auto& credit = *static_cast<ConstructionCredit*>(payload);
    credit.block = ::nfs::memory::runtime::Allocate(0x7c);
    credit.armed = true;
    credit.result = credit.block == nullptr ? nullptr : cPathLine::Construct(credit.block);
    credit.armed = false;
}
void* MakePath() {
    ConstructionCredit credit;
    platform::RunWithRuntimeCleanup(ConstructPath, ReleaseConstruction, &credit);
    return credit.result;
}

float RoundSignedLevel(int level) {
    float result;
    // Native FILD/FSTP follows ClearStages and rounds under the current x87 CW.
    asm volatile("fildl %[level]\n\tfstps %[result]"
        : [result] "=m"(result) : [level] "m"(level) : "memory", "st");
    return result;
}

// Update consumes a raw DWORD. Passing it via FLD/FST could quiet a signalling
// NaN before the accepted path operation has used it.
__attribute__((always_inline)) inline void AdvancePath(void* path, unsigned step) {
    unsigned ignored;
    asm volatile("pushl %[step]\n\tmovl %[path],%%ecx\n\tcall %P[advance]\n\t"
        : "=a"(ignored)
        : [path] "S"(path), [step] "r"(step), [advance] "i"(&cPathLine::Update)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

class Envelope {
public:
    explicit Envelope(SFXObj_PFEATrax* owner) : owner_(owner) {}

    void ConfigureTransition() const {
        void* const world = CurrentWorld();
        if (WordAt(world, 0x70) == 10) {
            if (WordAt(world, 0x74) != 10 && Path() == nullptr) EnterStateTen();
        } else if (WordAt(world, 0x74) == 10) {
            LeaveStateTen();
        }
    }
    void RetireCompleted() const {
        void* const held = Path();
        if (held != nullptr &&
            *reinterpret_cast<volatile unsigned char*>(
                static_cast<unsigned char*>(held) + 0x78) != 0 &&
            WordAt(CurrentWorld(), 0x70) != 10) {
            cPathLine::Destroy(static_cast<cPathLine*>(held));
            ::nfs::memory::runtime::Release(held);
            PublishPath(nullptr);
        }
    }
    int AdvanceAndPublish(volatile Word& step) const {
        void* const held = Path();
        if (held != nullptr) AdvancePath(held, step);
        void* const current = Path();
        const int level = current == nullptr ? 0xffff :
            math::IntegerConversion::ToInt32(FloatAt(current, 0x74));
        WordAt(owner_, 0x158) = __builtin_bit_cast(unsigned, level);
        return level;
    }
private:
    void* Path() const { return reinterpret_cast<void*>(WordAt(owner_, 0x154)); }
    void PublishPath(void* path) const {
        WordAt(owner_, 0x154) = reinterpret_cast<unsigned>(path);
    }
    void EnterStateTen() const {
        void* const path = MakePath();
        PublishPath(path);
        // Native still calls AddStage when allocation returned null.
        cPathLine::AddStage(path, 65535.0f, 630.0f, 1000, 5);
        cPathLine::AppendContinuous(Path(), 0x44e10000u, 1000, 5);
    }
    void LeaveStateTen() const {
        void* const held = Path();
        const int level = held == nullptr ? 0x708 :
            math::IntegerConversion::ToInt32(FloatAt(held, 0x74));
        if (held == nullptr) PublishPath(MakePath());
        void* const current = Path();
        if (current != nullptr) {
            cPathLine::ClearStages(current);
            const float first = RoundSignedLevel(level);
            cPathLine::AddStage(Path(), first, 65535.0f, 1000, 5);
        }
    }
    SFXObj_PFEATrax* owner_;
};
static_assert(offsetof(SFXObj_PFEATrax, field_154) == 0x154);
static_assert(offsetof(SFXObj_PFEATrax, field_158) == 0x158);
} // namespace

__attribute__((noipa, force_align_arg_pointer))
int PursuitStateEnvelope::UpdateIncoming(SFXObj_PFEATrax* owner, volatile Word* stepBits) {
    const Envelope envelope(owner);
    envelope.ConfigureTransition();
    envelope.RetireCompleted();
    return envelope.AdvanceAndPublish(*stepBits);
}

__attribute__((naked, noipa))
int NFS_THISCALL PursuitStateEnvelope::Update(SFXObj_PFEATrax*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&PursuitStateEnvelope::UpdateIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004df7e0, nfs::audio::PursuitStateEnvelope::Update);
NFS_DIAGNOSTIC_CODE(0x004df7e0, nfs::audio::PursuitStateEnvelope::Update);
