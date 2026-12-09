#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/fecarrecord.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep31 {
const char* NFS_THISCALL ManufacturerName_581790(void* self);
}  // namespace nfs::sweep31



// FECarRecord, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x00591160, 217 bytes. Name hash of the car: the manufacturer name
// (0x581790) -- empty answers 0x9BB9CCC3 at once -- and the front-end
// collection of key +0x4 bound on the stack (0x51e1a0, released by
// 0x45a430) give "CARNAME_<maker>_<name +0x18 of the layout>" (0x515e20,
// 0x80 bytes); its upper-case hash (0x5af1c0) is answered when the string
// table knows it (0x56bb80, key in edx), else 0x9BB9CCC3.
// Thiscall, no stack words, bare ret.
unsigned NFS_THISCALL NameHash_591160(void* self) {
    auto* const fecarrecord = static_cast<FECarRecord*>(self);
    using MakerFn = const char* NFS_THISCALL(void*);
    using CompareFn = int(const char*, const char*);
    using BindFn = void* NFS_THISCALL(void*, unsigned, unsigned, void*);
    using FormatFn = int(char*, unsigned, const char*, ...);
    using HashFn = unsigned(const char*);
    using FindFn = unsigned NFS_REGPARM3(unsigned, unsigned);
    const char* const maker = ::nfs::Named<MakerFn>(&::nfs::sweep31::ManufacturerName_581790)(self);
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(maker, ImageText(NFS_AT(sharedZeroSentinel))) == 0) {
        return 0x9bb9ccc3u;
    }
    alignas(4) unsigned char handle[0x14];
    CodeAt<BindFn>(0x0051e1a0u)(handle, fecarrecord->field_4, 0,
                                nullptr);
    char text[0x80];
    ::nfs::CodeAt<FormatFn>(0x00515e20u)(text, 0x80, ImageText(NFS_AT(rdata_008A182C)), maker,
                                  At<const char*>(At<void*>(handle, 0x8),
                                                  0x18));
    const unsigned hash = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);
    const unsigned found = ::nfs::Named<FindFn>(&::nfs::frontend::FindByHash)(0, hash);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
    return found != 0 ? hash : 0x9bb9ccc3u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00591160, nfs::frontend::NameHash_591160);
NFS_DIAGNOSTIC_CODE(0x00591160, nfs::frontend::NameHash_591160);
