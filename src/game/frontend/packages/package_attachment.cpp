#include "game/frontend/packages/package_attachment.h"

namespace nfs::frontend {
// Full physical EAX from the accepted queue entry. Its undocumented original
// residues and the bridge's private argument homes are not newly proved.
extern "C" unsigned PackageAttachmentQueueReply(FEngine*,
                                                const volatile PackageAttachmentPacket*);
namespace {
constexpr unsigned kAttachmentDeparted = 0x55d1e635u;
constexpr unsigned kAttachmentArrived = 0xabc08912u;

unsigned QueueAttachmentMessage(FEngine* heldEngine, FEPackage* owner,
                                volatile PackageAttachmentPacket& packet,
                                unsigned message, FEObject* sender, void* target) {
    // The caller samples engine before these actual native outgoing stores.
    packet.extra = nullptr;
    packet.target = target;
    packet.owner = owner;
    packet.sender = sender;
    packet.message = message;
    return PackageAttachmentQueueReply(heldEngine, &packet);
}
}  // namespace

unsigned FEPackage::AnnounceAttachmentDepartureBorrowed(
    volatile PackageAttachmentPacket& packet) {
    auto* const fields = static_cast<volatile FEPackage*>(this);
    FEObject* const previous = fields->attachedObject;
    if (previous == nullptr) return 0;
    FEngine* const firstEngine = fields->engine;
    QueueAttachmentMessage(firstEngine, this, packet, kAttachmentDeparted,
                           nullptr, previous);
    // The first post may replace both attachment and engine. Native samples
    // the current attachment before sampling the engine for its second post.
    FEObject* const current = fields->attachedObject;
    FEngine* const secondEngine = fields->engine;
    return QueueAttachmentMessage(secondEngine, this, packet, kAttachmentDeparted,
                                  current, reinterpret_cast<void*>(0xfffffffbu));
}

unsigned FEPackage::PublishAttachmentBorrowed(
    FEObject* heldObject, unsigned departureReply, volatile PackageAttachmentPacket& packet) {
    auto* const fields = static_cast<volatile FEPackage*>(this);
    unsigned reply = departureReply;
    if (heldObject != nullptr) {
        FEngine* const firstEngine = fields->engine;
        QueueAttachmentMessage(firstEngine, this, packet, kAttachmentArrived,
                               nullptr, heldObject);
        FEngine* const secondEngine = fields->engine;
        reply = QueueAttachmentMessage(secondEngine, this, packet, kAttachmentArrived,
                                       heldObject, reinterpret_cast<void*>(0xfffffffbu));
    }
    // This held object was read from original S4 only after both departure
    // posts and the native conditional EDI save. Publish after arrival posts.
    fields->attachedObject = heldObject;
    return reply;
}
}  // namespace nfs::frontend
