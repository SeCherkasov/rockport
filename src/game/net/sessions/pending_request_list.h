#pragma once
#include "core/original.h"

namespace nfs::net {
// Borrows the request ring/cache owner; no complete object layout is declared.
class PendingRequestList final {
public:
    // Native thiscall1: original owner in ECX, unsigned handle, void, RET4.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) Cancel(
        void* owner, unsigned handle);
    // Adds a built request at the selected end and returns its full handle.
    // The low byte of atHead is the insertion selector.
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
    AllocateAndLink(void* owner, unsigned tag, const void* payload,
                    unsigned callback, void* context, unsigned first,
                    unsigned second, unsigned atHead);
private:
    struct Cancellation;
};
} // namespace nfs::net
