#include "game/script/speedscript.h"

#include <bit>
#include "core/hook.h"

namespace nfs::script {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace

// 461BC0: grow if full, publish the new count, then clear the returned record.
void* NFS_THISCALL SpeedScript::AppendZeroedEntry(void* self) {
    const unsigned capacity = At<unsigned>(self, 0x158);
    if (At<unsigned>(self, 0x154) == capacity) {
        ::nfs::script::SpeedScript::ReserveEntries(
            self, std::bit_cast<int>(capacity * 4u) / 3 + 1);
    }
    const unsigned count = At<unsigned>(self, 0x154);
    unsigned* const entry = At<unsigned*>(self, 0x15c) + count * 3u;
    At<unsigned>(self, 0x154) = count + 1u;
    entry[0] = 0u;
    entry[1] = 0u;
    entry[2] = 0u;
    return entry;
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00461bc0, nfs::script::SpeedScript::AppendZeroedEntry);
NFS_DIAGNOSTIC_CODE(0x00461bc0, nfs::script::SpeedScript::AppendZeroedEntry);
