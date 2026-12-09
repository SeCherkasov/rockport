#include "game/video/streams/video_chunk_channel.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/legacy/class_008c2930.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void* NFS_THISCALL Decode_7fa6d1(void* self, void* chunk);
}  // namespace nfs::video



// Next to video/madframe.cpp: the step of the MAD decoder that picks the
// chunk to decode (skipping ahead when the caller is behind) and hands it to
// the frame decoder 0x007FA6D1 there.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// VideoChunkChannel owns the MAD chunk fetch/return transaction.
// 0x007FA6D1 (video/madframe.cpp): thiscall, `ret 0x4`, the frame in eax.
using Decode_7fa8f6Fn = void* NFS_THISCALL(void* self, void* chunk);
// Slot 0x14 of the decoder's table: the frame given back, as madframe.cpp.
using Release_7fa8f6Fn = void NFS_THISCALL(void* self, void* frame);

// 0x007FA8F6, 176 bytes. One chunk fetched into the frame slot [ebp-4].
// When nothing is pending (+0xC zero) and the wanted frame `target` is more
// than two past the counter at +0x1C, chunks are returned and fetched until
// one is tagged 'MADk' 0x4D41446B (0x007FA918..0x007FA93A); when it is one
// or two past, that many times a chunk tagged 'MADe' 0x4D414465 is swapped
// for the next (0x007FA93E..0x007FA969). A chunk in hand is decoded, given
// back, and the decoded frame answered. With no chunk the reference frame
// at +0x18, if any, goes back through slot 0x14 and the field is cleared;
// the answer is zero. thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Step_7fa8f6(void* self, int target) {
    auto* const object = static_cast<::nfs::video::Class_008C2930*>(self);
    void* chunk;
    VideoChunkChannel::FetchMad(self, &chunk);
    if (object->field_c == 0) {
        const int ahead = target - At<int>(self, 0x1c);
        if (ahead > 2) {
            do {
                VideoChunkChannel::ReturnMad(self, chunk);
                VideoChunkChannel::FetchMad(self, &chunk);
            } while (VideoChunkChannel::ReadMadTag(chunk) !=
                     0x4d41446bu);
        } else if (ahead > 0) {
            int left = ahead;
            do {
                if (VideoChunkChannel::ReadMadTag(chunk) ==
                    0x4d414465u) {
                    VideoChunkChannel::ReturnMad(self, chunk);
                    VideoChunkChannel::FetchMad(self, &chunk);
                }
            } while (--left != 0);
        }
    }

    if (chunk != nullptr) {
        void* const frame =
            ::nfs::Named<Decode_7fa8f6Fn>(&::nfs::video::Decode_7fa6d1)(self, chunk);
        VideoChunkChannel::ReturnMad(self, chunk);
        return frame;
    }
    void* const reference = At<void*>(self, 0x18);
    if (reference != nullptr) {
        Slot<Release_7fa8f6Fn>(self, 0x14)(self, reference);
        At<void*>(self, 0x18) = nullptr;
    }
    return nullptr;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fa8f6, nfs::video::Step_7fa8f6);
NFS_DIAGNOSTIC_CODE(0x007fa8f6, nfs::video::Step_7fa8f6);
