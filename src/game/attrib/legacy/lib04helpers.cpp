#include "game/frontend/garage/customization_mode.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Bodies of EA library unit 04 that have no file of their own yet.

namespace nfs::attrib {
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

namespace {
// 0x00575B00 -- cdecl, no arguments: the byte at 0x0091D3D0.
// 0x00582030..0x005825D0 -- thiscall, `ret 0x4`: scale one field of the
// stats block by the factor (passed as its bit pattern).
using Scale7af330Fn = void NFS_THISCALL(void* stats, unsigned factor);
}  // namespace

// 0x007AF330, 288 bytes. Applies part `part` to the stats block when both
// are non-null, the part is not a stock one (+0x1C) and either flag bit 0
// of [0x0091CF90]+0x12C or the byte 0x009B9E8D is set: the part kind +0x10
// picks one of ten field scalers (table 0x007AF450/0x007AF47C), with
// factor 0.75 when 0x00575B00 answers non-zero, else 1.0. stdcall (ecx is
// never read), `ret 0x8`.
void NFS_THISCALL Apply_7af330(void* /*self*/, void* part, void* stats) {
    if (part == nullptr || stats == nullptr ||
        At<unsigned char>(part, 0x1c) != 0) {
        return;
    }
    if ((At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) & 1) == 0 &&
        Global<unsigned char>(NFS_AT(bss_009B9E8D)) == 0) {
        return;
    }
    const unsigned factor =
        ::nfs::frontend::customization_mode::IsBackRoom() != 0 ? 0x3f400000u
                                                        : 0x3f800000u;
    unsigned scaler;
    switch (At<int>(part, 0x10)) {
    case 0x17:
    case 0x69:
        scaler = CodeAddress(0x005821e0u);
        break;
    case 0x2c:
        scaler = CodeAddress(0x00582540u);
        break;
    case 0x3e:
        scaler = CodeAddress(0x005824b0u);
        break;
    case 0x3f:
        scaler = CodeAddress(0x00582270u);
        break;
    case 0x42:
        scaler = CodeAddress(0x00582390u);
        break;
    case 0x4c:
        scaler = CodeAddress(0x005820c0u);
        break;
    case 0x4d:
        scaler = CodeAddress(0x00582150u);
        break;
    case 0x4e:
        scaler = CodeAddress(0x00582420u);
        break;
    case 0x53:
    case 0x5b:
    case 0x63:
    case 0x64:
    case 0x65:
    case 0x66:
    case 0x67:
    case 0x68:
    case 0x6b:
    case 0x6c:
    case 0x6d:
    case 0x6e:
    case 0x6f:
    case 0x70:
    case 0x73:
    case 0x7b:
        scaler = CodeAddress(0x00582030u);
        break;
    case 0x83:
        scaler = CodeAddress(0x005825d0u);
        break;
    default:
        return;
    }
    ::nfs::CodeAt<Scale7af330Fn>(scaler)(stats, factor);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007af330, nfs::attrib::Apply_7af330);
NFS_DIAGNOSTIC_CODE(0x007af330, nfs::attrib::Apply_7af330);
