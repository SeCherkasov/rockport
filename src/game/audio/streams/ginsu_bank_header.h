#pragma once
#include "core/original.h"
namespace nfs::audio {
struct GinsuBankState;
class GinsuBankHeader final {
public:
    // The block pointer is held before the descriptor is cleared. Original
    // incoming S4 then becomes the signed minimum-gap scratch. Only AL is status.
    static char NFS_THISCALL Parse(GinsuBankState* owner, const void* block);
private:
    static char ParseIncoming(GinsuBankState* owner, volatile unsigned* incoming);
};
} // namespace nfs::audio
