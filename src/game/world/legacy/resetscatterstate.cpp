#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/legacy/rain.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math



// ResetScatterState, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

// 0x007C4B80 is the CRT's _ftol: it truncates st(0) toward zero into edx:eax
// and the caller here keeps only eax. The conversion spells that rounding
// exactly, which is why the call is written as the conversion rather than
// through a helper whose argument has no C++ spelling.
inline int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

}  // namespace


// 0x0074AB20. The scatter state reset from the globals at 0x00904A20 and
// twenty records refilled from the generator.
//
// The first half is copying: three floats from 0x00904A90 to +0x3420, three
// from 0x00904A20 to +0x3440, one from 0x00904A2C to +0x3460, and the number at
// 0x00904A80 both whole at +0x33F4 and halved at +0x33F8.
//
// The refill happens only when 0x009B3788 no longer holds what 0x00904A2C
// holds, and the last thing it does is make them agree again -- so it is a
// once-per-change rebuild rather than a per-frame one. Twenty sixteen byte
// records from +0x36C8 get two centred draws, one negated draw taken off the
// band's own base, and a fourth field pinned at about minus a hundred thousand.
// The three source floats step by sixteen every ten records, the base by four.
//
// The draws are used at register width: 0x0045DA70 leaves its answer in st(0)
// and the original never rounds it through a slot before subtracting, which is
// why the call is typed to return a long double here and a float in the two
// neighbours where the original does round it.
void NFS_THISCALL ResetScatterState_74ab20(void* self) {
    auto* const obj = static_cast<nfs::world::Rain*>(self);
    using WideRandomFn = long double(float);

    ::nfs::StoreWordAt(
        NFS_AT(data_00904AD4),
        static_cast<float>(Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - Constant(NFS_AT_INT(data_00904AD8))));

    ::nfs::StoreWord(self, 0x33f4, Global<unsigned>(NFS_AT(data_00904A80)));
    obj->field_33f8 = static_cast<float>(Wide(Constant(NFS_AT_INT(data_00904A80))) *
                                                 Constant(NFS_AT_INT(sharedGeneralHalf)));

    ::nfs::StoreWord(self, 0x3420, NFS_OBJ(data_00904A90));
    obj->field_3424 = Constant(NFS_AT_INT(data_00904A94));
    obj->field_3428 = Constant(NFS_AT_INT(data_00904A98));

    ::nfs::StoreWord(self, 0x3440, NFS_OBJ(data_00904A20));
    obj->field_3444 = Constant(NFS_AT_INT(data_00904A24));
    obj->field_3448 = Constant(NFS_AT_INT(data_00904A28));

    ::nfs::StoreWord(self, 0x3460, Global<unsigned>(NFS_AT(data_00904A2C)));

    if (!(Constant(NFS_AT_INT(bss_009B3788)) == Constant(NFS_AT_INT(data_00904A2C)))) {
        unsigned char* out = static_cast<unsigned char*>(self) + 0x36c8;
        unsigned char* source = static_cast<unsigned char*>(self) + 0x3440;
        unsigned char* band = static_cast<unsigned char*>(self) + 0x3460;
        for (int left = 2; left != 0; --left) {
            for (int step = 10; step != 0; --step) {
                const float first = At<float>(source, 0x00);
                At<float>(out, 0x00) = static_cast<float>(
                    ::nfs::Named<WideRandomFn>(&::nfs::math::RandomScaled)(first) -
                    Wide(first) * Constant(NFS_AT_INT(sharedGeneralHalf)));

                const float second = At<float>(source, 0x04);
                At<float>(out, 0x04) = static_cast<float>(
                    ::nfs::Named<WideRandomFn>(&::nfs::math::RandomScaled)(second) -
                    Wide(second) * Constant(NFS_AT_INT(sharedGeneralHalf)));

                const long double third =
                    ::nfs::Named<WideRandomFn>(&::nfs::math::RandomScaled)(
                        At<float>(source, 0x08));
                ::nfs::StoreWord(out, 0x0c, 0xc7c34ff3u);
                At<float>(out, 0x08) =
                    static_cast<float>(-third - At<float>(band, 0x00));

                out += 0x10;
            }
            band += 4;
            source += 0x10;
        }
        ::nfs::StoreWordAt(NFS_AT(bss_009B3788), Global<unsigned>(NFS_AT(data_00904A2C)));
    }

    const long double slope =
        (Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - Constant(NFS_AT_INT(bss_009B0A40))) *
        Constant(NFS_AT_INT(data_00904AD8));
    const int scaled =
        TruncateToInt(static_cast<long double>(At<unsigned>(self, 0x294)) *
                      slope);
    obj->field_33ec = static_cast<float>(slope);
    obj->field_33e4 = scaled;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074ab20, nfs::world::ResetScatterState_74ab20);
NFS_DIAGNOSTIC_CODE(0x0074ab20, nfs::world::ResetScatterState_74ab20);
