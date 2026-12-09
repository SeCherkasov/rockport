#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/legacy/fengine.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/packages/fepackagereader.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddEntry_5b9110(void* self, const char* name, unsigned kind);
void* NFS_STDCALL MakeFieldedObject_5bf360(void* name);
void* NFS_THISCALL FindByName_5b2d10(void* self, const char* name);
}  // namespace nfs::frontend
namespace nfs::math {
}  // namespace nfs::math
namespace nfs::straight {
void* NFS_THISCALL Construct_5bc240(void* self);
}  // namespace nfs::straight
namespace nfs::sweep06 {
}  // namespace nfs::sweep06

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// Replaces a field's value buffer (+0x20) with a fresh copy of `value`:
// the old one is freed (0x652B10) and, when the field has a size (+0x18),
// that many bytes are allocated (0x652AD0) and copied (dword run and byte
// tail). As the two halves of 0x5BF620 do it inline.
inline void SetFieldValue_5bf620(void* field, const void* value) {
    ::nfs::memory::runtime::Release(At<void*>(field, 0x20));
    At<void*>(field, 0x20) = nullptr;
    const unsigned size = At<unsigned>(field, 0x18);
    if (size != 0) {
        void* const copy = ::nfs::memory::runtime::Allocate(size);
        At<void*>(field, 0x20) = copy;
        CopyBlock(copy, value, At<unsigned>(field, 0x18));
    }
}

// 0x005BF620, 230 bytes. Makes a fielded object (0x5BF360) with two
// kind-3 fields, "Upper Left" and "Lower Right" (0x5B9110), then sets the
// first found by name (0x5B2D10) to (0, 0) and the one after it (+0x4) to
// (1, 1). Answers the object. Stdcall, one argument, `ret 0x4`.
void* NFS_STDCALL MakeRectObject_5bf620(void* name) {
    using MakeFn = void* NFS_STDCALL(void*);
    using AddFieldFn = void NFS_THISCALL(void*, const char*, unsigned);
    using GetFieldFn = void* NFS_THISCALL(void*, const char*);
    void* const object = ::nfs::Named<MakeFn>(&::nfs::frontend::MakeFieldedObject_5bf360)(name);
    ::nfs::Named<AddFieldFn>(&::nfs::frontend::AddEntry_5b9110)(object, ImageText(NFS_AT(rdata_008A2E84)), 3);
    ::nfs::Named<AddFieldFn>(&::nfs::frontend::AddEntry_5b9110)(object, ImageText(NFS_AT(rdata_008A2E78)), 3);
    float value[2] = {0.0f, 0.0f};
    void* const upper =
        ::nfs::Named<GetFieldFn>(&::nfs::frontend::FindByName_5b2d10)(object, ImageText(NFS_AT(rdata_008A2E84)));
    SetFieldValue_5bf620(upper, value);
    void* const lower = At<void*>(upper, 0x4);
    value[0] = 1.0f;
    value[1] = 1.0f;
    SetFieldValue_5bf620(lower, value);
    return object;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bf620, nfs::frontend::MakeRectObject_5bf620);
NFS_DIAGNOSTIC_CODE(0x005bf620, nfs::frontend::MakeRectObject_5bf620);
