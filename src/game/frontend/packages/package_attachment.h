#pragma once

#include "game/frontend/packages/fepackage.h"

namespace nfs::frontend {
// The native five-word QueueMessage packet, published in descending address
// order. Its base is S-18 for departure and S-1c for arrival in SetAttached.
struct __attribute__((may_alias)) PackageAttachmentPacket {
    unsigned message;
    FEObject* sender;
    FEPackage* owner;
    void* target;
    void* extra;
};
static_assert(offsetof(PackageAttachmentPacket, message) == 0);
static_assert(offsetof(PackageAttachmentPacket, sender) == 4);
static_assert(offsetof(PackageAttachmentPacket, owner) == 8);
static_assert(offsetof(PackageAttachmentPacket, target) == 12);
static_assert(offsetof(PackageAttachmentPacket, extra) == 16);
static_assert(sizeof(PackageAttachmentPacket) == 20);
}  // namespace nfs::frontend
