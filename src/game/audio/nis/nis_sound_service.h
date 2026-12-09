#pragma once
#include "core/original.h"
namespace nfs::audio {
// NIS sound operations use the registered 40000050 object, never incoming self.
class NISSoundService {
public:
    static unsigned NFS_THISCALL FinishPlayback(void* unreadSelf);
    static unsigned NFS_THISCALL FinishSequence(void* unreadSelf);
    static unsigned FinishSequenceBody();
};
}
