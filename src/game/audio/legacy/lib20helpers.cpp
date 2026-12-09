#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_chain_table.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Bodies of EA library unit 20 that have no file of their own yet.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00822454, 34 bytes. Under the library lock (0x0081BCCB / 0x0081BCD9,
// cdecl, no words) unlinks a stream node: 0x0082175F (cdecl, two words)
// with the words at +0x4 and +0x28 of the record. Answers its result.
// cdecl, `ret`.
using Lock822454Fn = int();

int Unlink_822454(void* record) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int result = StreamChainTable::Unlink(
        At<int>(record, 0x4), At<void*>(record, 0x28));
    ::nfs::audio::AudioLibraryMutex::Leave();
    return result;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00822ECF, 40 bytes. Stores a float into slot `column` of the array the
// row record points at (+0x38 of the 0x5C-byte row `row` in the table the
// pointer 0x009C2520 holds; fld/fstp through the FPU) and marks the row
// dirty with byte +1. The table pointer is read again for the mark.
// cdecl, ret.
void SetSlot_822ecf(int row, int column, float value) {
    const volatile float wide = value;
    unsigned char* const table = Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable));
    float* const slots = At<float*>(table, row * 0x5c + 0x38);
    slots[column] = wide;
    unsigned char* const again =
        const_cast<unsigned char* const volatile&>(
            Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)));
    At<unsigned char>(again, row * 0x5c + 1) = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00822454, nfs::audio::Unlink_822454);
NFS_DIAGNOSTIC_CODE(0x00822454, nfs::audio::Unlink_822454);
NFS_BIND_CODE(0x00822ecf, nfs::audio::SetSlot_822ecf);
NFS_DIAGNOSTIC_CODE(0x00822ecf, nfs::audio::SetSlot_822ecf);
