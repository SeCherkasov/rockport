#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/state/listener_vectors.h"
#include "game/audio/controllers/rear_position_sound_controller.h"
#include "game/math/vectors/spanvector.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
// Keep the accepted base boundary's actual declaration. The raw call below
// transports its physical EAX without giving this void API an invented return.
void NFS_THISCALL UpdateParams_4c6250(void*, unsigned);

// Native L=(EBP&-16)-64. These are borrowed native cells, not a copied packet.
struct __attribute__((may_alias)) RearPositionFrame {
    unsigned savedEsi;
    unsigned unk_04[2];
    unsigned amount;
    unsigned direction[3];
    unsigned unk_1c;
    unsigned reference[3];
    unsigned unk_2c;
    unsigned scratch[3];
};
static_assert(sizeof(RearPositionFrame) == 0x3c);
static_assert(offsetof(RearPositionFrame, amount) == 0x0c);
static_assert(offsetof(RearPositionFrame, direction) == 0x10);
static_assert(offsetof(RearPositionFrame, reference) == 0x20);
static_assert(offsetof(RearPositionFrame, scratch) == 0x30);

namespace {
struct __attribute__((may_alias)) RearSourceState {
    unsigned char unk_00[0x10];
    unsigned direction[3];
    unsigned char unk_1c[0x24];
    unsigned origin[3];
};
struct __attribute__((may_alias)) RearSourceOwner {
    unsigned char unk_00[0x10];
    int referenceIndex;
    unsigned char unk_14[0x20];
    RearSourceState* state;
};
struct __attribute__((may_alias)) RearMode {
    unsigned char unk_00[0xc4];
    int shape;
};
struct __attribute__((may_alias)) RearControlView {
    unsigned char unk_00[0x14];
    RearSourceOwner* owner;
    RearMode* mode;
    unsigned char unk_1c[0x44];
    unsigned rearPoint[3];
};
static_assert(offsetof(RearSourceState, origin) == 0x40);
static_assert(offsetof(RearSourceOwner, state) == 0x34);
static_assert(offsetof(RearControlView, rearPoint) == 0x60);

template<class T> inline T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
inline long double Wide(long double value) {
    asm volatile("" : "+t"(value) : : "memory");
    return value;
}
inline float Float(unsigned word) { return __builtin_bit_cast(float, word); }
inline unsigned Rounded(long double value) {
    return __builtin_bit_cast(unsigned, static_cast<float>(value));
}
}  // namespace

unsigned long long RearPositionSoundController::PrepareRearPoint(
    RearPositionSoundController* self, RearPositionFrame* storage) {
    auto* view = reinterpret_cast<volatile RearControlView*>(self);
    auto* frame = static_cast<volatile RearPositionFrame*>(storage);
    auto* initialOwner = Held(static_cast<volatile RearSourceOwner*>(view->owner));
    auto* state = Held(static_cast<volatile RearSourceState*>(initialOwner->state));

    // Native holds Y and Z in x87 before publishing raw X. The initial amount
    // store falls between the two FST32 publications, including alias cases.
    asm volatile("flds 0x44(%0)\n\tmov 0x40(%0),%%eax\n\t"
                 "flds 0x48(%0)\n\tmov %%eax,0x60(%1)\n\t"
                 "fxch %%st(1)\n\tfstps 0x64(%1)\n\t"
                 "movl $0x40000000,0x0c(%2)\n\tfstps 0x68(%1)"
                 : : "r"(state), "r"(self), "r"(storage)
                 : "eax", "memory");

    // Both pointers are deliberately fresh after all three origin stores.
    auto* owner = Held(static_cast<volatile RearSourceOwner*>(view->owner));
    state = Held(static_cast<volatile RearSourceState*>(owner->state));
    frame->direction[0] = state->direction[0];
    const unsigned directionY = Held(state->direction[1]);
    const unsigned directionZ = Held(state->direction[2]);
    frame->direction[1] = directionY;
    auto* mode = Held(static_cast<volatile RearMode*>(view->mode));
    frame->direction[2] = directionZ;
    const int shape = mode->shape;
    if (shape == 0 || shape == 1) return 0;

    // Positive indices select row1; zero and every negative index select row0.
    const unsigned row = owner->referenceIndex > 0 ? 1u : 0u;
    using RawWord [[gnu::may_alias]] = unsigned;
    const auto* reference = reinterpret_cast<const volatile RawWord*>(
        &ListenerVectors().points[row]);
    const unsigned referenceY = Held(reference[1]);
    const unsigned referenceX = Held(reference[0]);
    const unsigned pointX = Held(view->rearPoint[0]);
    frame->reference[1] = referenceY;
    frame->scratch[0] = pointX;
    frame->reference[0] = referenceX;
    const unsigned pointY = Held(view->rearPoint[1]);
    return (1ull << 32) | pointY;
}

void RearPositionSoundController::PublishRearPoint(
    RearPositionSoundController* self, RearPositionFrame* storage,
    long double step) {
    auto* view = reinterpret_cast<volatile RearControlView*>(self);
    auto* frame = static_cast<volatile RearPositionFrame*>(storage);
    // X/Y products round in the original scratch cells. Z remains wide until
    // its final addition; X and Y sums remain wide across that publication.
    frame->scratch[0] = Rounded(static_cast<long double>(Float(frame->direction[0])) * step);
    frame->scratch[1] = Rounded(static_cast<long double>(Float(frame->direction[1])) * step);
    const long double movedZ = Wide(step * static_cast<long double>(Float(frame->direction[2])));
    const unsigned productX = Held(frame->scratch[0]);
    const unsigned baseX = Held(view->rearPoint[0]);
    const long double movedX = Wide(static_cast<long double>(Float(productX)) +
                                    static_cast<long double>(Float(baseX)));
    const unsigned productY = Held(frame->scratch[1]);
    const unsigned baseY = Held(view->rearPoint[1]);
    const long double movedY = Wide(static_cast<long double>(Float(productY)) +
                                    static_cast<long double>(Float(baseY)));
    frame->scratch[2] = Rounded(movedZ + static_cast<long double>(Float(view->rearPoint[2])));
    const unsigned resultZ = Held(frame->scratch[2]);
    view->rearPoint[2] = resultZ;
    view->rearPoint[0] = Rounded(movedX);
    // Pin public X before Y narrowing, including a compiler private FST32 spill.
    view->rearPoint[1] = Rounded(Wide(movedY));
}

unsigned NFS_THISCALL RearPositionSoundController::Update(
    RearPositionSoundController*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $60,%%esp\n\tpush %%esi\n\t"
        // ESI's save is at (EBP & -16)-64, independent of entry alignment.
        ".cfi_escape 0x10,0x06,0x08,0x75,0x00,0x09,0xf0,0x1a,0x09,0xc0,0x22\n\t"
        "mov %%ecx,%%esi\n\tmov %%esp,%%eax\n\t"
        "sub $96,%%esp\n\tpush %%eax\n\tpush %%esi\n\tcall %P0\n\tadd $104,%%esp\n\t"
        "test %%edx,%%edx\n\tje 2f\n\tmov %%eax,%%ecx\n\t"
        "lea 32(%%esp),%%edx\n\tpush %%edx\n\tlea 52(%%esp),%%eax\n\tpush %%eax\n\t"
        "movl $0,48(%%esp)\n\tmov %%ecx,60(%%esp)\n\tmovl $0,64(%%esp)\n\t"
        "call %P1\n\tfsubs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tflds " NFS_ASM_AT(sharedAudioAndMathFloat2, +0x0, 0x00897dd0) "\n\tadd $8,%%esp\n\t"
        "fcomp %%st(1)\n\tfnstsw %%ax\n\ttest $5,%%ah\n\tjnp 1f\n\t"
        "fstps 12(%%esp)\n\tjmp 2f\n\t1: fstp %%st(0)\n\t"
        "2: flds 12(%%esp)\n\tmov 8(%%ebp),%%edx\n\tfchs\n\tpush %%edx\n\t"
        // Preserve the native base-call word while the C++ stage works below it.
        "lea 4(%%esp),%%ecx\n\tsub $96,%%esp\n\tsub $12,%%esp\n\tfstpt (%%esp)\n\t"
        "push %%ecx\n\tpush %%esi\n\tcall %P2\n\tadd $116,%%esp\n\t"
        "mov %%esi,%%ecx\n\tcall %P3\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4\n\t"
        : : "i"(&PrepareRearPoint), "i"(&::nfs::math::Distance3),
            "i"(&PublishRearPoint), "i"(&UpdateParams_4c6250));
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x004e5a80, nfs::audio::RearPositionSoundController::Update);
NFS_DIAGNOSTIC_CODE(0x004e5a80, nfs::audio::RearPositionSoundController::Update);

#endif
