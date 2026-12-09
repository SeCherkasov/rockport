#pragma once
#include "core/original.h"

namespace nfs::net {
// A deletion borrows its pending-name buffer until Complete empties it.
// The frontend supplies the static storage returned by OnceObject_7939a0.
class PersonaDeletionRequest final {
public:
    // Native thiscall3, full signed request identifier, RET 0xC.
    static int NFS_THISCALL __attribute__((force_align_arg_pointer)) Start(
        char* pendingName, const char* name, void* first, void* second);
    // Native cdecl3 callback, unused first word, void reply, RET 0.
    static void __attribute__((force_align_arg_pointer)) Complete(
        void* unused, void* record, char* pendingName);

private:
    struct Request;
    struct Reply;
};
} // namespace nfs::net
