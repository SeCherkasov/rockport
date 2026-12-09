#pragma once

#include <cstddef>

namespace nfs::sim {
struct SimAttachments;
struct ModelAttachmentEntry;

// View from the model's interface at +0x2c. Only its attachment slot is
// established here; the model's remaining interfaces keep their own owners.
struct __attribute__((may_alias)) ModelAttachmentBinding {
    unsigned char unknown00[0x34];
    SimAttachments* volatile attachments;

    bool Attach(void* object);

private:
    friend struct ModelAttachmentEntry;
    struct Operation;
    bool AttachArgument(void* const& object);
    static void AttachObject(void* operation);
    static void ReleaseUnpublished(void* operation);
};
static_assert(offsetof(ModelAttachmentBinding, attachments) == 0x34);
}  // namespace nfs::sim
