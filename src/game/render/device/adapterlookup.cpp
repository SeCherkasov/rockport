#include "game/render/device/adapter_tuning_table.h"
#include "core/hook.h"

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006CB220, 27 bytes. 0x006CB190 with the identifier's VendorId
// (+0x428) and DeviceId (+0x42C); its answer is left in st(0) untouched,
// so it is declared wide. Cdecl, bare `ret`.
long double AdapterTuning_6cb220(void* identifier) {
    return AdapterTuningTable::Lookup(
        At<unsigned>(identifier, 0x428), At<unsigned>(identifier, 0x42c));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006cb220, nfs::render::AdapterTuning_6cb220);
NFS_DIAGNOSTIC_CODE(0x006cb220, nfs::render::AdapterTuning_6cb220);
