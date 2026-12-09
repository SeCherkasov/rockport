#pragma once
#include "core/original.h"
namespace nfs::audio {
struct MixMapInboxRecord;
class MixMapRecordInbox final {
public:
    static MixMapInboxRecord* NFS_THISCALL Initialize(MixMapInboxRecord* record);
    static MixMapInboxRecord* NFS_THISCALL Capture(MixMapInboxRecord* record);
    // Opaque native route/scan reply; immediate dispatch ignores the word.
    static unsigned ApplyLowWord();
    static unsigned ResetPublication();
};
} // namespace nfs::audio
