#include "game/message/events/infraction_event.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {

InfractionEvent* InfractionEvent::Initialize(unsigned value) {
    auto& storage = *static_cast<volatile InfractionEvent*>(this);
    // The logical size is 16 even though this constructor receives 12 bytes.
    storage.event.bytes = 0x10;
    storage.event.vtable = NFS_AT(rdata_008A72F0, 8);
    storage.kind = value;
    return this;
}

}  // namespace nfs::message
