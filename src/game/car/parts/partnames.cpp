#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
const char* GetCarPartNameFromID(int id);
}  // namespace nfs::car



// The name of a car part slot by its number (car/loader.cpp).

namespace nfs::car {

// 0x00747B00, 16 bytes. GetCarPartNameFromID (0x00739FF0, cdecl, the id;
// answers the name) for the word; ecx is not looked at. stdcall, one word,
// `ret 4`.
using Name747b00Fn = const char*(int id);

const char* NFS_STDCALL PartName_747b00(int id) {
    return ::nfs::Named<Name747b00Fn>(&::nfs::car::GetCarPartNameFromID)(id);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00747b00, nfs::car::PartName_747b00);
NFS_DIAGNOSTIC_CODE(0x00747b00, nfs::car::PartName_747b00);
