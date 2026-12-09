#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math



// AverageKeyedDirections, zEcstasy.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) {
    return value;
}

}  // namespace




// 0x004FBB20. For every slot of the object's own table, gather the directions
// of all the entries in the caller's sorted array that carry that slot's key,
// average them into one unit vector and hand it to 0x006BE570.
//
// `self` +0x84 is the table: +0x04 its rows, twelve bytes each -- key at +0,
// a bitmask at +4, and at +8 the handle the answer is reported against -- and
// +0x0A a signed short count of them.
//
// `items` is an array of `count` pointers, sorted by the key each one holds at
// its own +0. Each record also carries a shift at +4 and three signed bytes at
// +5, +6 and +7: a direction with each component in units of 1/127, which is
// what 0x00890BF0 is.
//
// The array is searched by halving, and the search is the reason this body is
// as long as it is. MSVC compiled it so that the loop exits through the top of
// itself: the found index is tested before each probe, not after, and the
// bottom only asks whether the window is still open. Finding a match is not the
// end of it either -- the array may hold several records under one key and the
// search lands on an arbitrary one, so the index is then walked backwards to
// the first of the run before the run is walked forwards.
//
// Only records whose bit is set in the row's mask contribute. Each contributing
// direction is normalised on its own before it is added, so the sum is of unit
// vectors and the average that comes out of the second normalise is a
// direction, not a resultant. Both normalise calls pass one address as both
// arguments -- 0x0045F490 in place -- and that is written here the way the
// original wrote it rather than through a copy, because the function is defined
// to allow it and reading it as a copy would be reading it wrong.
void NFS_THISCALL AverageKeyedDirections_4fbb20(void* self, void** items,
                                                int count) {
    using NormaliseFn = void(float*, const float*);
    using ReportFn = void NFS_THISCALL(void*, void*, float, float, float);

    void* const table = At<void*>(self, 0x84);
    if (table == nullptr) {
        return;
    }
    if (items == nullptr) {
        return;
    }
    if (count <= 0) {
        return;
    }
    const int rows = At<short>(table, 0x0a);
    if (rows <= 0) {
        return;
    }

    const float scale = NFS_OBJ(earlySharedFloatOneOver127);

    unsigned offset = 0;
    for (int remaining = rows; remaining != 0; --remaining, offset += 0xc) {
        unsigned char* const row =
            static_cast<unsigned char*>(At<void*>(table, 0x04)) + offset;
        const unsigned mask = At<unsigned>(row, 0x04);
        const unsigned key = At<unsigned>(row, 0x00);

        float total[3] = {0.0f, 0.0f, 0.0f};

        int low = 0;
        int high = count - 1;
        int at = -1;
        if (high < 0) {
            continue;
        }
        for (;;) {
            if (at != -1) {
                break;
            }
            const int middle = (high + low) / 2;
            const unsigned probe =
                *static_cast<const unsigned*>(items[middle]);
            if (key < probe) {
                high = middle - 1;
            } else if (key <= probe) {
                at = middle;
            } else {
                low = middle + 1;
            }
            if (low > high) {
                break;
            }
        }
        if (at == -1) {
            continue;
        }

        if (at > 0) {
            void* const* back = items + (at - 1);
            while (*static_cast<const unsigned*>(*back) == key) {
                --at;
                --back;
                if (at <= 0) {
                    break;
                }
            }
        }

        while (at < count) {
            void* const record = items[at];
            if (At<unsigned>(record, 0x00) != key) {
                break;
            }
            // `shl edx,cl` takes the count modulo thirty-two on this machine;
            // spelled out so the C++ shift is defined for the same inputs.
            const unsigned bit = 1u << (At<unsigned char>(record, 0x04) & 31u);
            if ((mask & bit) != 0) {
                float direction[3];
                direction[0] = static_cast<float>(
                    static_cast<long double>(
                        static_cast<int>(At<signed char>(record, 0x05))) *
                    Wide(scale));
                direction[1] = static_cast<float>(
                    static_cast<long double>(
                        static_cast<int>(At<signed char>(record, 0x06))) *
                    Wide(scale));
                direction[2] = static_cast<float>(
                    static_cast<long double>(
                        static_cast<int>(At<signed char>(record, 0x07))) *
                    Wide(scale));
                ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(direction, direction);
                total[0] = static_cast<float>(Wide(total[0]) +
                                              Wide(direction[0]));
                total[1] = static_cast<float>(Wide(total[1]) +
                                              Wide(direction[1]));
                total[2] = static_cast<float>(Wide(total[2]) +
                                              Wide(direction[2]));
            }
            ++at;
        }

        ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(total, total);
        ::nfs::CodeAt<ReportFn>(0x006be570u)(self, At<void*>(row, 0x08),
                                             total[0], total[1], total[2]);
    }
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004FBB20, nfs::render::AverageKeyedDirections_4fbb20);
NFS_DIAGNOSTIC_CODE(0x004FBB20, nfs::render::AverageKeyedDirections_4fbb20);
