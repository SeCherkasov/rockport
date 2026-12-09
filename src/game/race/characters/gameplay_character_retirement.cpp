#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/object_index_storage.h"
#include "game/race/characters/gameplay_character.h"
#include "game/race/status/race_progress_thresholds.h"

#include "core/original.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double UMath_Normalize(float* vector);
}  // namespace nfs::math



namespace nfs::race {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The virtual whose slot lies at `offset` bytes into the table.
template <class Fn>
Fn* Slot(void* self, unsigned offset) {
    unsigned char* const table = At<unsigned char*>(self, 0);
    return *reinterpret_cast<Fn**>(table + offset);
}

}  // namespace

// 0x005EB800. Whether the player still counts as on course. The mode byte at
// +0x4C has to be 4 or 5 and the value the object at +0x6C answers with has to
// be at or above 0x008933D4; then each of the 0x0092CF64 nodes on the list at
// 0x0092CF5C is asked for its own two points. A node that has both, and whose
// segment is long enough and points the same way as the player's, is a pass;
// a node that fails either test ends the walk with a `false`.
bool GameplayCharacter::IsNoLongerUseful() {
    const unsigned char mode = state;
    if (mode != 4 && mode != 5) {
        return false;
    }
    {
        void* const source = attachedObject;
        if (Slot<float NFS_THISCALL(void*)>(source, 0x60)(source) <
            NFS_OBJ(sharedGeneralHalf)) {
            return false;
        }
    }

    void* node = nullptr;
    if (Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u))) != 0) {
        node = At<void*>(Global<void*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(6u))), 0);
    }
    int index = 0;
    if (Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u))) <= 0) {
        return true;
    }
    do {
        void* ahead = Slot<void* NFS_THISCALL(void*)>(node, 0x04)(node);
        if (Slot<int NFS_THISCALL(void*)>(node, 0x58)(node) == 0 && ahead != nullptr) {
            ahead = Slot<void* NFS_THISCALL(void*)>(ahead, 0x54)(ahead);
            if (ahead != nullptr) {
                void* const source = attachedObject;
                const float* const mine =
                    Slot<const float* NFS_THISCALL(void*)>(source, 0x0c)(source);
                float here[3];
                here[0] = mine[0];
                here[1] = mine[1];
                here[2] = mine[2];

                const float* const theirs =
                    Slot<const float* NFS_THISCALL(void*)>(node, 0x0c)(node);
                float there[3];
                there[0] = theirs[0];
                there[1] = theirs[1];
                there[2] = theirs[2];

                float apart[3];
                apart[0] = here[0] - there[0];
                apart[1] = here[1] - there[1];
                apart[2] = here[2] - there[2];

                // 0x005EB8E6 compares the answer of 0x00410220 straight off
                // the register stack against ds:0x008A3720, so the length is
                // taken at full width; a `float` here would round it first.
                // The call also scales `apart` in place, and the dot product
                // below reads it scaled.
                if (::nfs::Named<long double(float*)>(&::nfs::math::UMath_Normalize)(apart) <
                    detail::ProgressScale()) {
                    return false;
                }

                float facing[3];
                Slot<void NFS_THISCALL(void*, float*)>(ahead, 0x34)(ahead, facing);
                const float along =
                    facing[2] * apart[2] + facing[1] * apart[1] + facing[0] * apart[0];
                // Native FCOMP tests C0 alone, so unordered also continues.
                if (along >= NFS_OBJ(sharedFloatZero)) {
                    return false;
                }
            }
        }
        node = CodeAt<void* NFS_THISCALL(void*, int)>(0x004790e0)(
            static_cast<unsigned char*>(node) + 8, 6);
        ++index;
    } while (index < Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u))));
    return true;
}

}  // namespace nfs::race
