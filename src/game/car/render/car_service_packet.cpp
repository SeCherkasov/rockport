#include "game/car/render/car_service_packet.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"

namespace nfs::car {
int IdForKey_73a040(unsigned key);

void CarServicePacket::ClearInitialPayload() {
    table = NFS_AT(rdata_008B4B64);
    unk_50 = 0;
    hiddenParts[0] = 0;
    hiddenParts[1] = 0;
    hiddenParts[2] = 0;
    flashing = 0;
    for (unsigned index = 0; index != 4; ++index) unk_04[index] = 0;
    unk_44 = 0;
    unk_48 = 0;
    for (unsigned index = 4; index != 16; ++index) unk_04[index] = 0;
}
void CarServicePacket::PublishSource(volatile CarServiceArguments& incoming) {
    // 741F7C..87: the BYTE publication precedes the second actual-cell read.
    visible = incoming.visible;
    distanceBits = incoming.distanceBits;
}
void CarServicePacket::SetRemainingDefaults() {
    unk_4c = 0;
    motionFlags = 0;
    lightFlags = 0;
    lampState = 0;
    unk_72 = 0;
    unk_78 = 1;
    unk_74 = 1;
    unk_7c = 0;
    unk_84 = 0;
    unk_88 = 0;
    unk_80 = 0;
    unk_90 = 0x3f800000u;
    unk_8c = 0;
    unk_94 = 0;
    unk_98 = 0;
    unk_9c = 0;
}
CarServicePacket* CarServicePacket::InitializeIncoming(volatile CarServiceArguments& incoming) {
    ClearInitialPayload();
    PublishSource(incoming);
    SetRemainingDefaults();
    return this;
}
void CarServicePacket::HidePart(const unsigned* key) {
    auto* packet = this;
    asm volatile("" : "+r"(packet) : : "memory");
    const int part = IdForKey_73a040(*key);
    if (part <= 0 || part >= 0x4c) return;
    const unsigned index = static_cast<unsigned>(part);
    const unsigned word = index >> 5;
    packet->hiddenParts[word] = packet->hiddenParts[word] | (1u << (index & 31));
}
namespace {
__attribute__((noipa)) CarServicePacket* InitializeCarServicePacket(
    CarServicePacket* packet, volatile CarServiceArguments* incoming) {
    return packet->InitializeIncoming(*incoming);
}
}
// The only ABI seam retains the original two physical argument cells.
// No resource/EH frame exists in the native packet constructor.
__attribute__((naked, noipa)) CarServicePacket* NFS_THISCALL ConstructCarServicePacket(
    CarServicePacket*, unsigned char, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[initialize]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [initialize] "i"(&InitializeCarServicePacket) : "memory");
}
void NFS_THISCALL HideCarServicePart(CarServicePacket* packet, const unsigned* key) {
    packet->HidePart(key);
}

unsigned CarServicePacket::Size() { return sizeof(CarServicePacket); }
}  // namespace nfs::car
NFS_BIND_CODE(0x00741f20, nfs::car::ConstructCarServicePacket);
NFS_DIAGNOSTIC_CODE(0x00741f20, nfs::car::ConstructCarServicePacket);
NFS_BIND_CODE(0x00745930, nfs::car::HideCarServicePart);
NFS_DIAGNOSTIC_CODE(0x00745930, nfs::car::HideCarServicePart);

NFS_BIND_CODE(0x00742060, nfs::car::CarServicePacket::Size);
NFS_DIAGNOSTIC_CODE(0x00742060, nfs::car::CarServicePacket::Size);
