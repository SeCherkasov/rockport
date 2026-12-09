#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

// Static initialisers that scale one constant by another (entries 20, 21
// and 64 of the initialiser table 0x008EA6E0). 0x009259BC is read mostly
// by math code (math/headingbasis.cpp, math/averagepid.cpp, which also
// reads its source 0x008F82FC); 0x00925E68 and 0x00925E6C have no other
// reader, and are placed by content.

namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00886C20, 19 bytes. 0x00925E68 = the float 0x00925B10 times the
// double 0x008987A8, product rounded once by the `fstp DWORD`. Cdecl.
void Initialise_886c20() {
    const long double product =
        static_cast<long double>(NFS_OBJ(bss_00925B10)) *
        NFS_OBJ(sharedDoubleHalf);
    Global<volatile float>(NFS_AT(bss_00925E68)) = static_cast<float>(product);
}

// 0x00886C40, 19 bytes. The same product into 0x00925E6C. Cdecl.
void Initialise_886c40() {
    const long double product =
        static_cast<long double>(NFS_OBJ(bss_00925B10)) *
        NFS_OBJ(sharedDoubleHalf);
    Global<volatile float>(NFS_AT(bss_00925E6C)) = static_cast<float>(product);
}

// 0x00887040, 19 bytes. 0x009259BC = the integer 0x008F82FC (`fild`,
// exact) times the float 0x008934E0, rounded once by the `fstp DWORD`.
// Cdecl.
void Initialise_887040() {
    const long double product =
        static_cast<long double>(NFS_OBJ(data_008F82FC)) *
        NFS_OBJ(sharedFloatOneThirtieth);
    Global<volatile float>(NFS_AT(bss_009259BC)) = static_cast<float>(product);
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeStartupProductScale() {
    NFS_OBJ(bss_00925B10) = std::bit_cast<float>(0x41855555u);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00886c20, nfs::math::Initialise_886c20);
NFS_DIAGNOSTIC_CODE(0x00886c20, nfs::math::Initialise_886c20);
NFS_BIND_CODE(0x00886c40, nfs::math::Initialise_886c40);
NFS_DIAGNOSTIC_CODE(0x00886c40, nfs::math::Initialise_886c40);
NFS_BIND_CODE(0x00887040, nfs::math::Initialise_887040);
NFS_DIAGNOSTIC_CODE(0x00887040, nfs::math::Initialise_887040);

NFS_BIND_CODE(0x00886c10, nfs::math::InitializeStartupProductScale);
NFS_DIAGNOSTIC_CODE(0x00886c10, nfs::math::InitializeStartupProductScale);
