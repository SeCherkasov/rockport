#include "game/render/device/resources.h"
#include "game/render/device/presentation_record.h"

#include "core/hook.h"
#include "core/original.h"
#include "platform/render.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {

template<class T>
struct __attribute__((may_alias)) Cell { T value; };

template<class T>
T Read(unsigned address) {
    return reinterpret_cast<volatile Cell<T>*>(address)->value;
}

// The adapter identifier is provider-owned output. Compare exactly the native
// 17-byte description prefix, stopping at the first mismatch.
bool IsPerfHudAdapter(const platform::render::AdapterInfo& identifier) {
    const auto* description =
        reinterpret_cast<const volatile unsigned char*>(identifier.description);
    const volatile unsigned char* expected =
        reinterpret_cast<const unsigned char*>(NFS_AT(rdata_008AE8E0));
    for (unsigned index = 0; index < 0x11u; ++index) {
        const unsigned char actual = description[index];
        const unsigned char wanted = expected[index];
        if (actual != wanted) { return false; }
    }
    return true;
}

} // namespace

DeviceResources::AdapterSelection DeviceResources::SelectAdapter(
    void* initialApi, unsigned defaultIndex) {
    AdapterSelection selected{defaultIndex};
    if (platform::render::AdapterCount(initialApi) == 0u) { return selected; }

    platform::render::AdapterInfo identifier;
    unsigned index = 0;
    for (;;) {
        void* const api = Read<void*>(NFS_AT(bss_00982BD8));
        platform::render::QueryAdapter(api, index, &identifier);
        if (IsPerfHudAdapter(identifier)) {
            selected.index = index;
            return selected;
        }
        void* const nextApi = Read<void*>(NFS_AT(bss_00982BD8));
        ++index;
        if (index >= platform::render::AdapterCount(nextApi)) { return selected; }
    }
}

void DeviceResources::ClearFirstFrame() {
    // Each callback can replace the published device. Borrow the fresh value
    // for the next operation rather than extending the first reference's life.
    void* device = Read<void*>(NFS_AT(bss_00982BDC));
    platform::render::BeginFrame(device);
    device = Read<void*>(NFS_AT(bss_00982BDC));
    platform::render::Clear(device, 0u, nullptr, 7u, 0u, 1.0f, 0u);
    device = Read<void*>(NFS_AT(bss_00982BDC));
    platform::render::EndFrame(device);
    device = Read<void*>(NFS_AT(bss_00982BDC));
    platform::render::Present(device);
}

long DeviceResources::CreateDevice() {
    static_assert(sizeof(long) == 4, "The device result is a signed 32-bit status");
    void* const initialApi = Read<void*>(NFS_AT(bss_00982BD8));
    const unsigned defaultIndex = Read<unsigned>(NFS_AT(bss_00982C14));
    const AdapterSelection selected = SelectAdapter(initialApi, defaultIndex);

    void* api = Read<void*>(NFS_AT(bss_00982BD8));
    long result = platform::render::CreateDevice(
        api, selected.index, detail::Presentation(),
        reinterpret_cast<void**>(NFS_AT(bss_00982BDC)));
    if (result != 0) {
        api = Read<void*>(NFS_AT(bss_00982BD8));
        const unsigned fallbackIndex = Read<unsigned>(NFS_AT(bss_00982C14));
        result = platform::render::CreateDevice(
            api, fallbackIndex, detail::Presentation(),
            reinterpret_cast<void**>(NFS_AT(bss_00982BDC)));
    }
    // Native's signed >0x8876086C comparison followed by ==0 admits only zero.
    // Keep the final creation result across all four initial-frame callbacks.
    if (result == 0) { ClearFirstFrame(); }
    return result;
}

} // namespace nfs::render

NFS_BIND_CODE(0x006bfbd0, nfs::render::DeviceResources::CreateDevice);
NFS_DIAGNOSTIC_CODE(0x006bfbd0, nfs::render::DeviceResources::CreateDevice);
