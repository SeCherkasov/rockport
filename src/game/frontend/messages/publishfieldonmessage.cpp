#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// PublishFieldOnMessage, EA library unit 03.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007AA8B0. Self is in ECX; the message is the second of five stack
// arguments ([esp+8]), and the callee removes all five words (ret 0x14).
// Where bit three or bit six of the flag word stands the field goes to +0x168
// as well, and the holder is read a second time for the second write -- which
// is what the original does.
void NFS_THISCALL PublishFieldOnMessage_7aa8b0(const void* self, unsigned,
                                               unsigned code, unsigned, unsigned,
                                               unsigned) {
    if (code != 0xc407210u) {
        return;
    }
    void* const holder = NFS_OBJ(bss_0091CF90, .field_00);
    const unsigned bits = At<unsigned>(holder, 0x12c);
    if (((bits >> 3) & 0x1u) == 0u && ((bits >> 6) & 0x1u) == 0u) {
        At<unsigned>(holder, 0x18) = At<unsigned>(self, 0x4c);
        return;
    }
    At<unsigned>(holder, 0x168) = At<unsigned>(self, 0x4c);
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x18) = At<unsigned>(self, 0x4c);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa8b0, nfs::frontend::PublishFieldOnMessage_7aa8b0);
NFS_DIAGNOSTIC_CODE(0x007aa8b0, nfs::frontend::PublishFieldOnMessage_7aa8b0);
