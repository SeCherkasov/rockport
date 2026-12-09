#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/device/adapter_tuning_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// One more device test beside render/isknowndevice.cpp: an NVIDIA part
// (vendor 0x10DE) looked up in the table of device levels.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006C1440, 58 bytes. True when the device is in the table for vendor
// 0x10DE (0x006CB1E0) and its level (0x006CB190) is at most the float at
// 0x00890D3C (2.0): `test ah,0x41` with `jp` sends both "greater" and
// "unordered" to false. The answer is al only. Nothing calls it directly.
// Cdecl, bare `ret`.
bool IsLowNvidiaDevice_6c1440(unsigned device) {
    if (!AdapterTuningTable::Contains(0x10deu, device)) {
        return false;
    }
    return AdapterTuningTable::Lookup(0x10deu, device) <=
           Global<const float>(NFS_AT(earlySharedFloatTwo));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006C1440, nfs::render::IsLowNvidiaDevice_6c1440);
NFS_DIAGNOSTIC_CODE(0x006C1440, nfs::render::IsLowNvidiaDevice_6c1440);
