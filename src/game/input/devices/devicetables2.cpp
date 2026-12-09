#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"


namespace nfs::input {

// 0x007F20B0, 5 bytes. Slot 0x14 of the device tables 0x008C2280,
// 0x008C22A0, 0x008C2308, 0x008C2328 and of 0x008C2370: answers 0 and
// reads nothing. Thiscall, one stack word, `ret 4`.
int NFS_THISCALL Nothing_7f20b0([[maybe_unused]] void* self,
                                [[maybe_unused]] unsigned word) {
    return 0;
}

}  // namespace nfs::input

NFS_BIND_CODE(0x007f20b0, nfs::input::Nothing_7f20b0);
NFS_DIAGNOSTIC_CODE(0x007f20b0, nfs::input::Nothing_7f20b0);
