#pragma once

#include "core/original.h"

namespace nfs::net {

// The existing 78CEA0 by-value packet: 28 raw DWORDs, followed separately by
// its trailing word. This record makes no claim about the live owner's size.
struct PresenceRecord {
    unsigned word[0x1c];
};
static_assert(sizeof(PresenceRecord) == 0x70);
static_assert(sizeof(int) == sizeof(unsigned));

int NFS_THISCALL PublishRecordLine_78cea0(void* self, PresenceRecord record,
                                       int trailing);

}  // namespace nfs::net
