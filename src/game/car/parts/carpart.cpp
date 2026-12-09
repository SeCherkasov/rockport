#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// CarPart, zWorld.obj.

namespace nfs::world {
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

// 0x00747A70, 38 bytes. CarPart::GetAppliedAttributeString: the entry of
// the string table at 0x009B09BC indexed by the second word of the part's
// attribute (CarPart::GetAttribute 0x00739730, thiscall on the same ecx,
// `ret 0x8`, with 0), or the fallback when there is no attribute.
// thiscall, `ret 0x8`.
using Applied747a70AttributeFn = void* NFS_THISCALL(void* part, unsigned key,
                                                    unsigned index);

const char* const* NFS_THISCALL GetAppliedAttributeString_747a70(
    void* part, unsigned key, const char* const* fallback) {
    void* const attribute =
        ::nfs::CodeAt<Applied747a70AttributeFn>(0x00739730u)(part, key, 0);
    if (attribute == nullptr) {
        return fallback;
    }
    return reinterpret_cast<const char* const*>(::nfs::world::VehiclePartRegistry().stringSlots) +
           At<unsigned>(attribute, 0x4);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00747a70, nfs::world::GetAppliedAttributeString_747a70);
NFS_DIAGNOSTIC_CODE(0x00747a70, nfs::world::GetAppliedAttributeString_747a70);

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00739730: thiscall over two words, `ret 0x8` at both exits, and its very
// first instruction is `mov ax,WORD PTR [ecx+0xa]` -- the object is read
// before anything else. Ours, as Lookup_739730 in car/findstage.cpp.
using LookupFn = void* NFS_THISCALL(void* self, void* first, void* second);

}  // namespace

// 0x00747AC0, and again at 0x00747AE0: twenty-nine bytes, byte for byte the
// same at both addresses, calling the same 0x00739730. MSVC 7.1 instantiated
// templates once per translation unit and did not fold the copies; the two are
// one body and are registered as one.
//
// Thiscall over two words. The object never appears in the body -- ecx is not
// written and not read -- but it is not absent: 0x00739730 opens on
// `mov ax,WORD PTR [ecx+0xa]`, so the object comes in through ecx and goes
// straight out again the same way. Written cdecl it would arrive as garbage.
// `ret 0x8` on both paths says the two words are the body's own to clean.
//
// The lookup is asked with a null second argument and its answer is the entry;
// the word at the entry's +0x4 is what the caller wanted. Nothing found leaves
// the second argument instead, so that word is a default and not a key.
void* NFS_THISCALL FieldOrDefault_747ac0(void* self, void* key,
                                         void* fallback) {
    void* const found =
        ::nfs::CodeAt<LookupFn>(0x00739730u)(self, key, nullptr);
    if (found == nullptr) {
        return fallback;
    }
    return At<void*>(found, 0x4);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00747ac0, nfs::frontend::FieldOrDefault_747ac0);
NFS_DIAGNOSTIC_CODE(0x00747ac0, nfs::frontend::FieldOrDefault_747ac0);
NFS_BIND_CODE(0x00747ae0, nfs::frontend::FieldOrDefault_747ac0);
NFS_DIAGNOSTIC_CODE(0x00747ae0, nfs::frontend::FieldOrDefault_747ac0);  // byte-identical twin
