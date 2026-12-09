#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/connections/car_sound_connection_detail.h"
#include "game/math/scalar/integer_conversion_x87.h"

namespace nfs::math { float* bScale(float*, const float*, float); }

namespace nfs::audio {
using namespace carconnectiondetail;
struct CarServiceFrame {
    CarSoundConn* self;
    const volatile unsigned* delta;
    alignas(16) unsigned char packet[0x104];
    volatile int credit;
    static void Run(void*);
    static void Cleanup(void*);
};
static_assert(offsetof(CarServiceFrame, packet) % 16 == 0);
namespace {
// The packet becomes owned only after its construction and after the owner
// argument has been published for the matrix-copy entry (4B1658..63).
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AttachState(CarServiceFrame& frame) {
    auto* const self = frame.self;
    const unsigned owner = self->reference.owner;
    auto* const state = self->state;
    auto* credit = &frame.credit;
    asm volatile("push %[owner]\n\tmov %[credit],%%eax\n\tmovl $0,(%%eax)\n\t"
                 "mov %[state],%%ecx\n\tadd $16,%%ecx\n\tcall %P[attach]"
      : : [owner] "m"(owner), [credit] "r"(credit), [state] "r"(state),
          [attach] "i"(&::nfs::math::CopyMatrixInto)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Preserve the two different raw-Z publication points and the state load
// between the source X and Y FLDs. The shared vector helpers move Z later.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AdvancePosition(CarSoundConn* self) {
    asm volatile(
      "mov 20(%%esi),%%eax\n\tflds 80(%%eax)\n\tmov 88(%%eax),%%edx\n\t"
      "flds 84(%%eax)\n\tmov %%edx,120(%%eax)\n\tfxch %%st(1)\n\t"
      "fstps 112(%%eax)\n\tfstps 116(%%eax)\n\t"
      "mov 32(%%esi),%%ecx\n\tflds (%%ecx)\n\tmov 20(%%esi),%%eax\n\t"
      "flds 4(%%ecx)\n\tmov 8(%%ecx),%%edx\n\tfxch %%st(1)\n\t"
      "fstps 80(%%eax)\n\tmov %%edx,88(%%eax)\n\tfstps 84(%%eax)"
      : "+S"(self) : : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)");
}

// 4B1762..18BB is one pending-packet interval. Subtract's last word becomes
// the rounded factor; Scale's three words remain through scalar publication,
// raw _ftol and Length's fourth word. Read the constants directly while the
// outgoing stack area is live.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishVelocityAndScalars(CarSoundConn* self, unsigned char* packet,
                               const volatile unsigned* delta) {
    const auto* one = reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface));
    const auto* angleScale = reinterpret_cast<const float*>(NFS_AT(sharedAngleUnitsPerRadian));
    asm volatile(
      "mov 20(%%esi),%%eax\n\tlea 112(%%eax),%%edx\n\tpush %%edx\n\t"
      "lea 80(%%eax),%%ecx\n\tpush %%ecx\n\tadd $144,%%eax\n\tpush %%eax\n\t"
      "call %P[subtract]\n\tflds %[one]\n\tfdivs (%%ebx)\n\t"
      "mov 20(%%esi),%%eax\n\tadd $8,%%esp\n\tadd $144,%%eax\n\tfstps (%%esp)\n\t"
      "push %%eax\n\tpush %%eax\n\tcall %P[scale]\n\t"
      "mov 20(%%esi),%%edx\n\tmov 4(%%edi),%%eax\n\tmov %%eax,476(%%edx)\n\t"
      "movzbl 224(%%edi),%%ecx\n\tmov 20(%%esi),%%edx\n\tmov %%ecx,468(%%edx)\n\t"
      "mov 20(%%esi),%%eax\n\tmov 228(%%edi),%%ecx\n\tmov %%ecx,472(%%eax)\n\t"
      "mov 20(%%esi),%%edx\n\tmov 8(%%edi),%%eax\n\tmov %%eax,480(%%edx)\n\t"
      "mov 20(%%esi),%%ecx\n\tmov 220(%%edi),%%edx\n\tmov %%edx,488(%%ecx)\n\t"
      "mov 20(%%esi),%%eax\n\tmov 12(%%edi),%%ecx\n\tmov %%ecx,128(%%eax)\n\t"
      "mov 20(%%esi),%%edx\n\tmov 16(%%edi),%%eax\n\tmov %%eax,160(%%edx)\n\t"
      "flds 20(%%edi)\n\tfmuls %[angleScale]\n\tcall %P[convert]\n\t"
      "mov 20(%%esi),%%ecx\n\tmovw %%ax,460(%%ecx)\n\t"
      "mov 20(%%esi),%%edx\n\tmov 44(%%edi),%%eax\n\tmov %%eax,500(%%edx)\n\t"
      "mov 20(%%esi),%%ecx\n\tmovb 48(%%edi),%%dl\n\tmovb %%dl,504(%%ecx)\n\t"
      "mov 20(%%esi),%%eax\n\tmov 52(%%edi),%%ecx\n\tmov %%ecx,572(%%eax)\n\t"
      "mov 20(%%esi),%%edx\n\tmov 56(%%edi),%%eax\n\tmov %%eax,576(%%edx)\n\t"
      "flds 60(%%edi)\n\tfchs\n\tmov 20(%%esi),%%ecx\n\tfstps 580(%%ecx)\n\t"
      "mov 20(%%esi),%%edx\n\tmov 64(%%edi),%%eax\n\tmov %%eax,172(%%edx)\n\t"
      "mov 32(%%esi),%%eax\n\tpush %%eax\n\tcall %P[length]\n\t"
      "mov 20(%%esi),%%ecx\n\tfstps 164(%%ecx)\n\t"
      "mov 20(%%esi),%%edx\n\tmov 232(%%edi),%%eax\n\tmov %%eax,568(%%edx)\n\t"
      "mov 20(%%esi),%%ecx\n\tmov 240(%%edi),%%edx\n\tmov %%edx,588(%%ecx)\n\t"
      "mov 20(%%esi),%%eax\n\tmov 244(%%edi),%%ecx\n\tmov %%ecx,596(%%eax)\n\t"
      "mov 20(%%esi),%%edx\n\tmov 248(%%edi),%%eax\n\tadd $16,%%esp\n\tmov %%eax,600(%%edx)"
      : "+S"(self), "+D"(packet), "+b"(delta)
      : [one] "m"(*one), [angleScale] "m"(*angleScale),
        [subtract] "i"(&math::Subtract3IntoFirst), [scale] "i"(&math::bScale),
        [convert] "i"(&::nfs::math::TruncateX87ToInt64), [length] "i"(&math::Length3)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The wheel pair loads Y before the fresh state read and then X. The load
// value is subtracted wide and rounded once directly into the wheel record.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishWheelVectors(CarSoundConn* self, unsigned char* packet, unsigned index, unsigned offset) {
    const auto* one = reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface));
    asm volatile(
      "flds 156(%%edi,%%ebx,8)\n\tmov 20(%%esi),%%ecx\n\t"
      "flds 152(%%edi,%%ebx,8)\n\tadd %[offset],%%ecx\n\t"
      "fstps 188(%%ecx)\n\tfstps 192(%%ecx)\n\t"
      "mov 20(%%esi),%%edx\n\tmov %[one],%%eax\n\tflds (%%eax)\n\t"
      "fsubs 28(%%edi,%%ebx,4)\n\tadd %[offset],%%edx\n\tfstps 200(%%edx)"
      : "+S"(self), "+D"(packet), "+b"(index)
      : [offset] "m"(offset), [one] "m"(one)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)");
}
}

void CarSoundConn::ResetUnserviced() {
    At<unsigned char>(state, 0x22c) = 0;
    constexpr unsigned vectors[] = {0x90u, 0x70u, 0x50u};
    for (unsigned base : vectors) {
        auto* const current = state;
        Store(current, base, 0);
        Store(current, base + 4, 0);
        Store(current, base + 8, 0);
    }
    Store(state, 0xa4, 0);
    for (unsigned i = 0; i != 4; ++i) state->wheels[i].Reset();
    auto* const current = reinterpret_cast<unsigned char*>(state) + 0x1d0;
    for (unsigned i = 0; i != 7; ++i) Store(current, i * 4, 0);
}
void CarSoundConn::PublishMotion(CarServiceFrame& frame) {
    At<unsigned char>(state, 0x22c) = 1;
    AdvancePosition(this);
    PublishVelocityAndScalars(this, frame.packet, frame.delta);
}
void CarSoundConn::PublishWheels(CarServiceFrame& frame) {
    auto* const packet = frame.packet;
    for (unsigned index = 0, offset = 0; index != 4; ++index, offset += 0x44) {
        const unsigned contact = Byte(packet, 0xd8 + index) != 0;
        Store(state, offset + 0xcc, contact);
        PublishWheelVectors(this, packet, index, offset);
        auto* const current = reinterpret_cast<unsigned char*>(state) + offset;
        auto* const previous = reinterpret_cast<attrib::CollectionHandle*>(current + 0xe4);
        auto* const previousKey = reinterpret_cast<attrib::Collection*>(Word(current, 0xd4));
        previous->SetCollection(previousKey);
        auto* const latest = reinterpret_cast<unsigned char*>(state) + offset;
        auto* const key = reinterpret_cast<attrib::Collection*>(Word(packet, 0x48 + index * 0x14));
        reinterpret_cast<attrib::CollectionHandle*>(latest + 0xd0)->SetCollection(key);
        const unsigned surface = Word(packet, 0xb8 + index * 4);
        Store(state, offset + 0xf8, surface);
        auto* const held = reinterpret_cast<unsigned char*>(state) + offset;
        At<unsigned char>(held, 0xfd) = Byte(held, 0xfc);
        auto* const currentState = state;
        const unsigned char terrain = Byte(packet, 0xec + index);
        At<unsigned char>(currentState, offset + 0xfc) = terrain;
        const unsigned slip = Word(packet, 0xc8 + index * 4);
        Store(state, offset + 0xc4, slip);
    }
}
void CarSoundConn::PublishGear(const CarServiceFrame& frame) {
    auto* const current = state;
    const unsigned gear = Word(frame.packet, 0x18);
    if (Word(current, 0x1f0) != gear) {
        Store(current, 0x1f0, gear);
        Store(state, 0x1ec, 1);
    } else Store(current, 0x1ec, 0);
}
void CarServiceFrame::Run(void* payload) {
    auto& frame = *static_cast<CarServiceFrame*>(payload);
    auto* const self = frame.self;
    AttachState(frame);
    const unsigned serviced = self->base.Service(reinterpret_cast<unsigned>(frame.packet));
    if ((serviced & 0xffu) == 0) self->ResetUnserviced();
    else {
        self->PublishMotion(frame);
        self->PublishWheels(frame);
        self->PublishGear(frame);
    }
    frame.credit = -1;
    Destroy_4ae660(frame.packet);
}
void CarServiceFrame::Cleanup(void* payload) {
    auto& frame = *static_cast<CarServiceFrame*>(payload);
    if (frame.credit >= 0) {
        frame.credit = -1;
        Destroy_4ae660(frame.packet);
    }
}
void CarSoundConn::UpdateState(const volatile unsigned& deltaWord) {
    if (NFS_OBJ(bss_00911FA8, .field_00) == nullptr || reference.owner == 0 || registered == 0) return;
    auto* const current = state;
    if (current == nullptr || Byte(current, 0x22d) == 0) return;
    CarServiceFrame frame;
    frame.self = this;
    frame.delta = &deltaWord;
    frame.credit = -1;
    Pkt_Car_Service_Pkt_Car_Service(frame.packet, reinterpret_cast<void*>(Word(current, 0x248)));
    platform::RunWithRuntimeCleanup(CarServiceFrame::Run, CarServiceFrame::Cleanup, &frame);
}
}
