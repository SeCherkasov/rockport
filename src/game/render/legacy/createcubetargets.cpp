#include "platform/render/materials.h"
#include "platform/render.h"
#include "game/render/shaders/shader_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render

namespace nfs::render {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006D4DC0. Thiscall (self), plain `ret`. Looks up thirteen parameters by
// name in the material at +0x48 of the object at 0x0093DEB8 and keeps
// the handles from +0x1FC to +0x230, skipping +0x20C.

void NFS_THISCALL BindParameters_6d4dc0(void* self) {
    void* const owner = ShaderRegistry::Read(16);
    auto lookup = [owner](unsigned name) {
        void* const effect = At<void*>(owner, 0x48u);
        return ::nfs::platform::render::FindMaterialParameter(
        static_cast<::nfs::platform::render::Material*>(effect), reinterpret_cast<const char*>(name));
    };
    At<void*>(self, 0x1fcu) = lookup(NFS_AT(rdata_008AFB04));
    At<void*>(self, 0x200u) = lookup(NFS_AT(rdata_008AFAEC));
    At<void*>(self, 0x204u) = lookup(NFS_AT(rdata_008AFADC));
    At<void*>(self, 0x208u) = lookup(NFS_AT(rdata_008AFACC));
    At<void*>(self, 0x210u) = lookup(NFS_AT(rdata_008AFAB8));
    At<void*>(self, 0x214u) = lookup(NFS_AT(rdata_008AFAA0));
    At<void*>(self, 0x218u) = lookup(NFS_AT(rdata_008AFA88));
    At<void*>(self, 0x21cu) = lookup(NFS_AT(rdata_008AFA70));
    At<void*>(self, 0x220u) = lookup(NFS_AT(rdata_008AFA5C));
    At<void*>(self, 0x224u) = lookup(NFS_AT(rdata_008AFA44));
    At<void*>(self, 0x228u) = lookup(NFS_AT(rdata_008AFA2C));
    At<void*>(self, 0x22cu) = lookup(NFS_AT(rdata_008AFA1C));
    At<void*>(self, 0x230u) = lookup(NFS_AT(rdata_008AFA08, __builtin_offsetof(::nfs::copy::Rdata_008AFA08, field_04)));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d4dc0, nfs::render::BindParameters_6d4dc0);
NFS_DIAGNOSTIC_CODE(0x006d4dc0, nfs::render::BindParameters_6d4dc0);
