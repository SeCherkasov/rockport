#include "game/anim/channels/delta_accumulators.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"




namespace nfs::audio {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004A1400. Move the cursor to a given row and accumulate everything between
// where it stood and where it lands. The row is clamped to the table: the
// count is the half-word at +0x8 of the description, and a row past the last
// becomes the last while a negative one becomes zero.
void NFS_THISCALL SeekAndAccumulate_4a1400(void* self, int row) {
    void* const description = At<void*>(self, 0xc);
    void* const table = At<void*>(description, 0x4);
    const int count = At<unsigned short>(description, 0x8);
    int wanted = row;
    if (wanted >= count) {
        wanted = count - 1;
    } else if (wanted < 0) {
        wanted = 0;
    }
    void* const seed = At<void*>(self, 0x14);
    const int width = At<unsigned short>(table, 0x0);
    ::nfs::anim::QuantisedRangeAccumulator::Accumulate(table, 0u, width,
                                             At<int>(self, 0x10), wanted, seed,
                                             seed);
    At<int>(self, 0x10) = wanted;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a1400, nfs::audio::SeekAndAccumulate_4a1400);
NFS_DIAGNOSTIC_CODE(0x004a1400, nfs::audio::SeekAndAccumulate_4a1400);
