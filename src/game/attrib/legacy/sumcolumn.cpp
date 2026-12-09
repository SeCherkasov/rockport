#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SumColumn, zGameplay.obj.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

}  // namespace

// 0x005FFE30. One cell of the grid at +0x1C3C, or the sum of a column of it.
//
// Without the flag it is a plain read: the cell is `((first * 16) + second) *
// 16 + third`, and nothing else happens.
//
// With the flag the two objects hanging off +0x0C and +0x10 of the thing at
// +0x1968 of the global at 0x0091E000 are handed to 0x005FA780 if they are
// there and their first word is clear, the count comes from 0x005D9A10, and
// the column is walked from the row after the first, sixteen floats apart.
// The walk stops at the row named by `second` and gives up entirely -- the
// answer is zero -- the moment a cell is not strictly positive, which is
// where an unordered comparison lands too. Only when `second` is the count
// itself does the first row join the sum, and by the same rule.
long double NFS_THISCALL SumColumn_5ffe30(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned char summed) {
    if (summed == 0u) {
        return At<float>(self, 0x1c3cu + (((first * 16u) + second) * 16u + third) * 4u);
    }

    void* const owner = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);

    ::nfs::attrib::GameplayVault* const before = At<::nfs::attrib::GameplayVault*>(owner, 0x0c);
    if (before != nullptr && before->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            before);
    }
    ::nfs::attrib::GameplayVault* const after = At<::nfs::attrib::GameplayVault*>(owner, 0x10);
    if (after != nullptr && after->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            after);
    }

    const unsigned rows = ::nfs::race::RaceParameters::CountRoutePointAttributes(
        At<::nfs::attrib::CollectionHandle*>(owner, 0x08));

    long double total = Constant(NFS_AT_INT(sharedFloatZero));
    if (rows > 1u) {
        unsigned char* cell = static_cast<unsigned char*>(self) +
                              (first * 256u + third) * 4u + 0x1c7c;
        for (unsigned row = 1u;; ++row, cell += 0x40) {
            const float value = At<float>(cell, 0);
            if (!(value > Constant(NFS_AT_INT(sharedFloatZero)))) {
                total = Constant(NFS_AT_INT(sharedFloatZero));
                break;
            }
            total += value;
            if (row == second || row + 1u >= rows) {
                break;
            }
        }
    }

    // Nothing rounds the running sum on the way out: the original falls
    // straight from `jne 0x005FFF23` into the pops and `ret 0x10`, so the
    // caller reads what `faddp` at 0x005FFED1 left on the register stack.
    if (second != rows) {
        return total;
    }

    const float head =
        At<float>(self, 0x1c3cu + (first * 256u + third) * 4u);
    if (!(head > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    // The same on this path: `fadd DWORD PTR [ecx]` at 0x005FFF11 with the
    // pops and `ret 0x10` behind it.
    return total + head;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ffe30, nfs::attrib::SumColumn_5ffe30);
NFS_DIAGNOSTIC_CODE(0x005ffe30, nfs::attrib::SumColumn_5ffe30);
