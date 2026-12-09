#include "game/net/containers/network_name_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::b15 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::net {

// =========================================================== unknown ====

using nfs::b15::At;

// ------------------------------------------------------------ lookup ----

// 0x00852FD0: cdecl (table, signed key), plain RET, full value word in EAX.
// NEG wraps INT_MIN; CDQ/IDIV keeps its signed remainder and division faults.
void* NetworkNameTable::FindInteger(const NetworkNameTable* table, int key) {
    const int slot = IntegerBucket(table, key);
    const IntegerNode* node =
        reinterpret_cast<const IntegerNode*>(table->buckets[slot]);
    while (node != nullptr) {
        if (node->key == key) {
            return reinterpret_cast<void*>(node->value);
        }
        node = node->next;
    }
    return nullptr;
}

// 0x008371A0. Bit 9 of the word at +0xF8 of what the argument points at.
unsigned Bit9_8371a0(const void* holder) {
    const void* const object = *static_cast<const void* const*>(holder);
    return (At<unsigned>(object, 0xf8) >> 9) & 1u;
}

// 0x0083E460. Optionally raise the counter at +0xC, then answer whether it
// is above zero. The counter is signed and the test is setg.
unsigned Retain_83e460(void* self, int raise) {
    if (raise != 0) {
        ++At<int>(self, 0xc);
    }
    return At<int>(self, 0xc) > 0 ? 1u : 0u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00852fd0, nfs::net::NetworkNameTable::FindInteger);
NFS_DIAGNOSTIC_CODE(0x00852fd0, nfs::net::NetworkNameTable::FindInteger);
NFS_BIND_CODE(0x008371a0, nfs::net::Bit9_8371a0);
NFS_DIAGNOSTIC_CODE(0x008371a0, nfs::net::Bit9_8371a0);
NFS_BIND_CODE(0x0083e460, nfs::net::Retain_83e460);
NFS_DIAGNOSTIC_CODE(0x0083e460, nfs::net::Retain_83e460);
