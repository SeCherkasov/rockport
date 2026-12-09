#include "game/race/status/race_status.h"
#include "core/hook.h"
#include "core/original.h"

// GRaceStatus_SetCheckpointTime, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x005DC2F0. One cell of a three-dimensional table of scalars at +0x1C3C,
// indexed sixteen by sixteen. thiscall, four words.
void RaceStatus::SetCheckpointTime(unsigned first, unsigned second,
                                   unsigned third, float value) {
    void* const self = this;
    const unsigned index = ((first * 0x10u + second) * 0x10u + third) * 4u;
    At<float>(self, 0x1c3cu + index) = value;
}

}  // namespace nfs::race

