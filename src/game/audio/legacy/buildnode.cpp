#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void Insert_824500(void** head, void* node);
}  // namespace nfs::audio



// BuildNode, EA library unit 21.

namespace nfs::audio {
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

// 0x00826749, 80 bytes. Builds one node for voice slot `index` (0x5C-byte
// records at [0x009C2520]): a block of desc+0x04 bytes from the arena
// (0x0081E9E7) is filled by the descriptor's routine at +0x0C (cdecl,
// three words: block, desc+0x00, the second argument), then gets
// +0x18 = halfword desc+0x08, +0x00 = desc+0x10, +0x04 = desc+0x14,
// byte +0x1A = 0, and is linked into the list at record+0x40
// (0x00824500). cdecl, `ret`; the caller 0x00824F9A ignores eax.
using Fill826749Fn = void(void* block, unsigned first, unsigned second);
using Insert826749Fn = void(void** head, void* node);

void BuildNode_826749(int index, unsigned second, const unsigned* desc) {
    unsigned char* const record =
        Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) + index * 0x5c;
    void* const block = ::nfs::audio::AudioRecordArena::Allocate(
        static_cast<int>(desc[1]));
    reinterpret_cast<Fill826749Fn*>(desc[3])(block, desc[0], second);
    At<unsigned short>(block, 0x18) = static_cast<unsigned short>(desc[2]);
    At<unsigned>(block, 0x0) = desc[4];
    At<unsigned>(block, 0x4) = desc[5];
    At<unsigned char>(block, 0x1a) = 0u;
    ::nfs::Named<Insert826749Fn>(&::nfs::audio::Insert_824500)(
        reinterpret_cast<void**>(record + 0x40), block);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00826749, nfs::audio::BuildNode_826749);
NFS_DIAGNOSTIC_CODE(0x00826749, nfs::audio::BuildNode_826749);
