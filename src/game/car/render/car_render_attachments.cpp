#include "game/car/render/car_render_conn.h"
#include "game/car/render/car_attachment_source.h"
#include "game/world/effects/skid_maker.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/math/transforms/transform.h"
#include "game/memory/legacy/memory.h"
#include "game/render/particles/emittergroup.h"
#include "core/hook.h"
#include <bit>

namespace nfs::sweep03 {
template<unsigned Magic, bool TakeAbs> int NFS_THISCALL FindTaggedFieldValue(void*);
}

namespace nfs::car {
// The pool block owns its copied matrix and borrows the emitter. Its release
// stays with the existing connection lifetime; loading does not add a credit.
struct __attribute__((may_alias)) CarAttachmentNode {
    CarAttachmentRing links;
    unsigned char unk_08[8];
    math::Matrix4 matrix;
    render::EmitterGroup* volatile emitter;
    volatile unsigned unk_54;
    unsigned char unk_58[8];
};
static_assert(offsetof(CarAttachmentNode, matrix) == 0x10);
static_assert(offsetof(CarAttachmentNode, emitter) == 0x50);
static_assert(sizeof(CarAttachmentNode) == 0x60);


namespace {
using AttachmentWord = unsigned __attribute__((may_alias));
void StoreRaw(float& destination, unsigned word) {
    *reinterpret_cast<volatile AttachmentWord*>(&destination) = word;
}
CarAttachmentNode* AllocateMatrixNode(const math::Matrix4& matrix) {
    auto* node = static_cast<CarAttachmentNode*>(
        memory::FastMem::Global().Allocate(sizeof(CarAttachmentNode), nullptr));
    if (node) {
        matrix.CopyTo(node->matrix);
        node->emitter = nullptr;
        node->unk_54 = 0;
    }
    return node;
}
CarAttachmentNode* CloneAttachment(AttachmentSourceEntry* entry) {
    auto* transform = entry->transform;
    if (transform) return AllocateMatrixNode(transform->matrix);

    // Native MOVs capture translation before Allocate; transport all sixteen
    // words without introducing FLD/FSTP on literal or NaN payloads.
    const unsigned x = entry->positionBits[0];
    const unsigned y = entry->positionBits[1];
    const unsigned z = entry->positionBits[2];
    math::Matrix4 matrix;
    const unsigned words[16] = {
        0x3f800000u, 0, 0, 0, 0, 0x3f800000u, 0, 0,
        0, 0, 0x3f800000u, 0, x, y, z, 0x3f800000u
    };
    for (unsigned index = 0; index != 16; ++index)
        StoreRaw(matrix.rows[index / 4][index % 4], words[index]);
    return AllocateMatrixNode(matrix);
}
CarAttachmentSource* AppendAttachment(
    CarAttachmentRing& ring, CarAttachmentNode* node,
    CarAttachmentSource* const volatile* incoming = nullptr) {
    // Native retains the splice even when Allocate returns null (750CB4,
    // 750DEC). Do not turn allocation failure into a silently skipped node.
    asm volatile("" : "+r"(node) : : "memory");
    auto* tail = ring.previous;
    tail->links.next = node;
    ring.previous = node;
    node->links.previous = tail;
    // First-loop 750CC1 captures the actual cell before the final next
    // publication (750CC4), including when that publication aliases it.
    CarAttachmentSource* fresh = incoming ? *incoming : nullptr;
    asm volatile("" : "+r"(fresh) : : "memory");
    node->links.next = reinterpret_cast<CarAttachmentNode*>(&ring);
    return fresh;
}
void ClonePrimary(CarAttachmentRing& destination, CarAttachmentSource* source,
                  CarAttachmentSource* const volatile& incoming) {
    auto* entry = source->primary.next;
    auto* end = reinterpret_cast<AttachmentSourceEntry*>(&source->primary);
    if (entry == end) return;
    do {
        auto* fresh = AppendAttachment(destination, CloneAttachment(entry), &incoming);
        // Only the first ring uses the refreshed actual-source boundary.
        entry = entry->next;
        end = reinterpret_cast<AttachmentSourceEntry*>(reinterpret_cast<unsigned>(fresh) +
            offsetof(CarAttachmentSource, primary));
    } while (entry != end);
}
void CloneSecondary(CarAttachmentRing& destination, CarAttachmentSource* source) {
    auto* end = reinterpret_cast<AttachmentSourceEntry*>(&source->secondary);
    auto* entry = source->secondary.next;
    while (entry != end) {
        AppendAttachment(destination, CloneAttachment(entry));
        entry = entry->next;
    }
}
void DisableAttachments(CarAttachmentRing& ring, CarAttachmentNode* node) {
    auto* end = reinterpret_cast<CarAttachmentNode*>(&ring);
    while (node != end) {
        auto* emitter = node->emitter;
        if (emitter) emitter->DisableEmission();
        node = node->links.next;
    }
}
}

void CarRenderConn::ConfigureAttachmentSector(CarAttachmentSource& source) {
    auto* owner = source.owner;
    if (!owner) return;
    void* record = owner->record;
    if (!record) return;
    const int reply = sweep03::FindTaggedFieldValue<0x1b0ea1a9u, true>(record);
    int count = static_cast<signed char>(reply);
    if (count == 0) {
        count = attachmentProfile[0x11c];
        if (count < 0) count = -count;
    }
    if (count == 0) return;
    // FILD + unsigned correction, wide doubling/division/subtraction, then
    // the exact F32 multiplier at 8AAE90 and a single FST32 into the owner.
    const long double doubled = static_cast<long double>(static_cast<unsigned>(count)) * 2.0L;
    attachmentSectorAngle = static_cast<float>((360.0L / doubled - 1.0L) *
        std::bit_cast<float>(0x3c8ef998u));
}

void CarRenderConn::AttachIncoming(CarAttachmentSource* const volatile& incoming) {
    auto* source = incoming;
    // Native EDI holds the initial source across the base notification and
    // sector/anchor callbacks, independently of later actual-cell reloads.
    asm volatile("" : "+r"(source) : : "memory");
    reinterpret_cast<world::VehicleRenderConn*>(this)->CompleteLoading(source);
    if (!source) return;
    ConfigureAttachmentSector(*source);
    source->SeedEffectAnchors(reinterpret_cast<unsigned char*>(this) + 0x90);
    if (primaryAttachments.next == reinterpret_cast<CarAttachmentNode*>(&primaryAttachments)) {
        ClonePrimary(primaryAttachments, source, incoming);
        source = incoming; // 750CD9, including the initially empty source ring.
    }
    if (secondaryAttachments.next == reinterpret_cast<CarAttachmentNode*>(&secondaryAttachments))
        CloneSecondary(secondaryAttachments, source);
}

void CarRenderConn::SetHidden(unsigned char hidden) {
    const unsigned flags = weatherFlags;
    if (static_cast<unsigned char>(flags & 1u) == hidden) return;
    if (hidden == 0) {
        weatherFlags = flags & ~1u;
        return;
    }
    weatherFlags = flags | 1u;
    *reinterpret_cast<volatile AttachmentWord*>(&phase) = 0;
    for (unsigned index = 0; index != 4; ++index) {
        auto* service = static_cast<unsigned char*>(wheelServices[index]);
        world::SkidMaker::StopSkid(service + 0x5c);
    }
    auto* node = secondaryAttachments.next;
    framePending = 1;
    DisableAttachments(secondaryAttachments, node);
    DisableAttachments(primaryAttachments, primaryAttachments.next);
}

namespace {
__attribute__((noipa)) void AttachIncoming(CarRenderConn* owner,
                                         CarAttachmentSource* const volatile* source) {
    owner->AttachIncoming(*source);
}
}
// Preserve the original source cell for 750CC1/750CD9 rather than borrowing
// a private C++ copy. The adapter owns no resources and has a stable CFA.
__attribute__((naked, noipa)) void NFS_THISCALL AttachCarRenderSource(
    CarRenderConn*, CarAttachmentSource*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[attach]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $4"
        : : [attach] "i"(&AttachIncoming) : "memory");
}
void NFS_THISCALL SetCarRenderHidden(CarRenderConn* owner, unsigned char hidden) {
    owner->SetHidden(hidden);
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00750b20, nfs::car::AttachCarRenderSource);
NFS_DIAGNOSTIC_CODE(0x00750b20, nfs::car::AttachCarRenderSource);
NFS_BIND_CODE(0x00747510, nfs::car::SetCarRenderHidden);
NFS_DIAGNOSTIC_CODE(0x00747510, nfs::car::SetCarRenderHidden);
