#include "game/audio/nodes/audio_node_list.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Leaves of the EA sound library (units 19 and 20, the AEMS player and its
// device layer): the library's own block copy, the link twin of
// Unlink_8196b3 on the global voice list at 0x009C1B5C, the output-mode
// read-back and a one-word list push. Belongs next to
// audio/aemsleaves.cpp and audio/sndsetup.cpp.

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

// 0x00819670, 35 bytes. Copies `count` bytes from `src` to `dst`: count/4
// dwords by `rep movsd`, the rest by `rep movsb`; answers `dst`. Called
// from eleven places in the sound library (0x00821C7C, 0x00822EF7,
// 0x008267DC, ...). Cdecl, bare `ret`.
void* CopyBlock_819670(void* dst, const void* src, unsigned count) {
    ::nfs::CopyBlock(dst, src, count);
    return dst;
}

// 0x0081962E, PushFront_81962e (audio/tableword.cpp): thiscall, one word,
// answers the node.

// 0x008196A4, 15 bytes. Puts a node at the front of the global voice list
// at 0x009C1B5C (0x0081962E) and answers what that answers. No caller or
// reference in the image; the twin of Unlink_8196b3. Cdecl, one word,
// `ret`.
void* Link_8196a4(void* node) {
    return ::nfs::audio::AudioNodeList::PushFront(
        reinterpret_cast<void*>(NFS_AT(bss_009C1B5C)), node);
}

// 0x0081B4F1, 15 bytes. The output mode kept at 0x0090BCE4 (written by
// Snd_System_SetOutputMode, audio/sndsetup.cpp) stored into `*out`;
// answers zero. No caller or reference in the image. Cdecl, bare `ret`.
int GetOutputMode_81b4f1(int* out) {
    *out = Global<int>(NFS_AT(data_0090BCE4));
    return 0;
}

// 0x00820D5F, 13 bytes. Pushes `node` on the one-word list whose head is
// `this`: node->next (+0x00) = head, head = node; eax leaves holding the
// node. No caller or reference in the image; it sits in the device layer
// of the sound library (unit 20, audio/ throughout). Thiscall, `ret 0x4`.
void* NFS_THISCALL Push_820d5f(void* self, void* node) {
    At<void*>(node, 0x0) = At<void*>(self, 0x0);
    At<void*>(self, 0x0) = node;
    return node;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819670, nfs::audio::CopyBlock_819670);
NFS_DIAGNOSTIC_CODE(0x00819670, nfs::audio::CopyBlock_819670);
NFS_BIND_CODE(0x008196a4, nfs::audio::Link_8196a4);
NFS_DIAGNOSTIC_CODE(0x008196a4, nfs::audio::Link_8196a4);
NFS_BIND_CODE(0x0081b4f1, nfs::audio::GetOutputMode_81b4f1);
NFS_DIAGNOSTIC_CODE(0x0081b4f1, nfs::audio::GetOutputMode_81b4f1);
NFS_BIND_CODE(0x00820d5f, nfs::audio::Push_820d5f);
NFS_DIAGNOSTIC_CODE(0x00820d5f, nfs::audio::Push_820d5f);
