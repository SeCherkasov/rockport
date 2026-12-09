#include "game/net/documents/web_offer_dispatch.h"
#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008b68f0.h"
#include "game/net/legacy/cwebofferug2.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int Shut_8428e0(void* offer);;
using Shut_8428e0Fn = int(void* offer);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Holders of a web offer at +0x4, torn down from frontend/fehelpers.cpp.

namespace nfs::frontend {
namespace {

// 0x008428E0 (net/offershut.cpp): cdecl, one word.
using ShutOfferFn = int (void* offer);

}  // namespace

// Shared by the CWebOfferUG2 and holder tables: promo submit is unsupported.
__attribute__((naked, noipa)) bool NFS_THISCALL FillInPromoSubmitData(void*, char*, int) {
    asm volatile("xorb %%al, %%al\n\tret $8" ::: "eax", "cc");
}

// 0x0078D1D0, 28 bytes. When the offer at +0x4 is set, shuts it down
// (0x008428E0) and clears the pointer. Thiscall, no stack words, bare
// `ret`.
void NFS_THISCALL Release_78d1d0(void* self) {
    auto* const obj = static_cast<::nfs::net::CWebOfferUG2*>(self);
    void* const offer = obj->field_4;
    if (offer != nullptr) {
        ::nfs::Named<::nfs::net::Shut_8428e0Fn>(&::nfs::net::Shut_8428e0)(offer);
        obj->field_4 = nullptr;
    }
}

// 0x007916D0, 34 bytes. Destructor body: the vtable 0x008B68F0 goes in,
// then the same release of the offer at +0x4. Thiscall, no stack words,
// bare `ret`.
void NFS_THISCALL Class_008B68F0::DestroyStorage(void* storage) {
    auto* const obj = static_cast<Class_008B68F0*>(storage);
    void* const offer = obj->field_4;
    obj->field_0 = ::nfs::net::WebOfferVtableAddress();
    if (offer != nullptr) {
        ::nfs::Named<::nfs::net::Shut_8428e0Fn>(&::nfs::net::Shut_8428e0)(offer);
        obj->field_4 = nullptr;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0078d1d0, nfs::frontend::Release_78d1d0);
NFS_DIAGNOSTIC_CODE(0x0078d1d0, nfs::frontend::Release_78d1d0);
NFS_BIND_CODE(0x007916d0, nfs::frontend::Class_008B68F0::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007916d0, nfs::frontend::Class_008B68F0::DestroyStorage);
NFS_BIND_CODE(0x00512340, nfs::frontend::Class_008B68F0::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00512340, nfs::frontend::Class_008B68F0::DestroyStorage);
NFS_BIND_CODE(0x005201c0,
            nfs::memory::DeleteOwnedStorage<0x005201c0,
                &nfs::frontend::Class_008B68F0::DestroyStorage>);
NFS_DIAGNOSTIC_CODE(0x005201c0,
            nfs::memory::DeleteOwnedStorage<0x005201c0,
                &nfs::frontend::Class_008B68F0::DestroyStorage>);

namespace nfs::frontend {

void NFS_THISCALL ReleaseWebOfferFromScreen(void* screen) {
    Release_78d1d0(static_cast<char*>(screen) + 0x2c);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005124b0, nfs::frontend::ReleaseWebOfferFromScreen);
NFS_DIAGNOSTIC_CODE(0x005124b0, nfs::frontend::ReleaseWebOfferFromScreen);

NFS_BIND_CODE(0x00512300, nfs::frontend::FillInPromoSubmitData);
NFS_DIAGNOSTIC_CODE(0x00512300, nfs::frontend::FillInPromoSubmitData);
