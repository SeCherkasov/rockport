#include "game/frontend/original_data/split_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// AngleForRevs, zFe2.obj.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0057A670, 112 bytes. Tachometer needle angle: v = rpm / 0x569730(max)
// kept wide; v < 0 (mask 0x5 with jp at 0x0057A68C) becomes 0, else
// v > 1 (mask 0x41 with jne at 0x0057A6A3) becomes 1; then v * 228 +
// 66 (0x8a0d78, 0x8a0d74), less 360 (0x890960) when above it (0x41,
// jne at 0x0057A6C4), and 360 - v when below 0 (0x5, jp at 0x0057A6D7).
// A NaN takes none of the four branches. Answers the wide value.
// Cdecl, bare ret.
long double AngleForRevs_57a670(float revs, unsigned limit) {
    using StepFn = float(unsigned);
    long double value = revs / ::nfs::CodeAt<StepFn>(0x00569730u)(limit);
    if (value < NFS_OBJ(sharedFloatZero)) {
        value = NFS_OBJ(sharedFloatZero);
    } else if (value > NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        value = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    value = value * NFS_OBJ(tachometerSweepDegrees) + NFS_OBJ(rdata_008A0D74);
    if (value > NFS_OBJ(sharedDegreesPerTurn)) {
        value = value - NFS_OBJ(sharedDegreesPerTurn);
    }
    if (value < NFS_OBJ(sharedFloatZero)) {
        value = NFS_OBJ(sharedDegreesPerTurn) - value;
    }
    return value;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057a670, nfs::frontend::AngleForRevs_57a670);
NFS_DIAGNOSTIC_CODE(0x0057a670, nfs::frontend::AngleForRevs_57a670);
