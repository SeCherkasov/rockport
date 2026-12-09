#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
long double CeilThroughFtol_5c8150(float value);
}  // namespace nfs::attrib
namespace nfs::world {
long double Floor_5c8180(float value);
}  // namespace nfs::world



// Paint, Peak, zWorld2.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005C8150 (ceil) and 0x005C8180 (floor) by truncation: cdecl, one stack
// float, `ret`, the answer left wide in st(0).
using Round76d3e0Fn = long double(float value);


// `add eax,0x20; jns; xor esi,esi; cmp eax,0x3f; mov esi,0x3f; jg`, the add
// wrapping as the register does.
inline int LowCell76d3e0(int value) {
    const int cell = static_cast<int>(static_cast<unsigned>(value) + 0x20u);
    if (cell < 0) {
        return 0;
    }
    return cell > 0x3f ? 0x3f : cell;
}

// `add eax,0x20; cmp eax,esi; jge; mov edi,esi`, then the same top clamp.
inline int HighCell76d3e0(int value, int low) {
    const int cell = static_cast<int>(static_cast<unsigned>(value) + 0x20u);
    if (cell < low) {
        return low;
    }
    return cell > 0x3f ? 0x3f : cell;
}

}  // namespace

// 0x0076D3E0, 221 bytes. Paints a strength over cells
// clamp(ceil(from - 0.5) + 32, 0, 63) .. clamp(floor(to + 0.5) + 32, low, 63)
// of the table at this (0x005C8150 and 0x005C8180, 0.5 at 0x008933D4; the
// ceil rounded by its fstp, the floor truncated wide). The strength is 1
// when !(value < 1) (`test ah,0x5; jp` at 0x0076D421, so NaN too), 0 when
// 0 > value (`test ah,0x41; jne` at 0x0076D436), else the value; times 255
// (0x00899DD8) and truncated, its low byte raises each cell to at least
// itself (`cmp cl,bl; ja`). The three _ftol calls keep the original order.
// Thiscall, `ret 0xc`.
void NFS_THISCALL Paint_76d3e0(void* self, float from, float to,
                               float value) {
    unsigned char* const cells = static_cast<unsigned char*>(self);
    volatile float lowEdge = static_cast<long double>(from) -
                             Global<const float>(NFS_AT(sharedGeneralHalf));
    volatile float raised =
        ::nfs::Named<Round76d3e0Fn>(&::nfs::attrib::CeilThroughFtol_5c8150)(lowEdge);
    volatile float highEdge = static_cast<long double>(to) +
                              Global<const float>(NFS_AT(sharedGeneralHalf));
    const long double lowered =
        ::nfs::Named<Round76d3e0Fn>(&::nfs::world::Floor_5c8180)(highEdge);
    float strength;
    if (!(value < Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))) {
        strength = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    } else if (Global<const float>(NFS_AT(sharedFloatZero)) > value) {
        strength = Global<const float>(NFS_AT(sharedFloatZero));
    } else {
        strength = value;
    }
    const unsigned char level = static_cast<unsigned char>(::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(strength) *
        Global<const float>(NFS_AT(sharedUnsignedByteMaximum))));
    const int low = LowCell76d3e0(::nfs::math::IntegerConversion::ToInt32(raised));
    int high = HighCell76d3e0(::nfs::math::IntegerConversion::ToInt32(lowered), low);
    const int first = low < 0 ? 0 : low;
    if (high > 0x3f) {
        high = 0x3f;
    }
    for (int index = first; index <= high; ++index) {
        const unsigned char cell = cells[index];
        cells[index] = cell > level ? cell : level;
    }
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0076D4C0, 152 bytes. The same window over the table (ceil rounded by
// its fstp, floor truncated wide) and the strongest cell in it (`cmp al,dl;
// jbe`, from 0), times 1/255 (0x00899DD0) left wide. Thiscall, `ret 0x8`.
long double NFS_THISCALL Peak_76d4c0(void* self, float from, float to) {
    const unsigned char* const cells = static_cast<unsigned char*>(self);
    volatile float lowEdge = static_cast<long double>(from) -
                             Global<const float>(NFS_AT(sharedGeneralHalf));
    volatile float raised =
        ::nfs::Named<Round76d3e0Fn>(&::nfs::attrib::CeilThroughFtol_5c8150)(lowEdge);
    volatile float highEdge = static_cast<long double>(to) +
                              Global<const float>(NFS_AT(sharedGeneralHalf));
    const long double lowered =
        ::nfs::Named<Round76d3e0Fn>(&::nfs::world::Floor_5c8180)(highEdge);
    const int low = LowCell76d3e0(::nfs::math::IntegerConversion::ToInt32(raised));
    const int high = HighCell76d3e0(::nfs::math::IntegerConversion::ToInt32(lowered), low);
    unsigned char best = 0;
    for (int index = low; index <= high; ++index) {
        if (cells[index] > best) {
            best = cells[index];
        }
    }
    return static_cast<long double>(static_cast<int>(best)) *
           Global<const float>(NFS_AT(sharedUnsignedByteNormalizationScale));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076d3e0, nfs::world::Paint_76d3e0);
NFS_DIAGNOSTIC_CODE(0x0076d3e0, nfs::world::Paint_76d3e0);
NFS_BIND_CODE(0x0076d4c0, nfs::world::Peak_76d4c0);
NFS_DIAGNOSTIC_CODE(0x0076d4c0, nfs::world::Peak_76d4c0);
