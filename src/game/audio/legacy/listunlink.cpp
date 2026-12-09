#include "core/hook.h"
#include "game/audio/device/sound_profile_tables.h"
#include "core/preserve.h"

namespace nfs::sweep11 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

// 0x00821C0C. Unlink an arbitrary `node` from `list`: fix the head/tail
// pointers if `node` was either end, relink its neighbours, and decrement
// the count. eax is left holding different things on different paths in
// the original (the node pointer on some, `node->prev` on the branch that
// happens to touch eax last) -- not a coherent answer, so this is void.
void ListUnlink_821c0c(void* list, void* node) {
    if (node == At<void*>(list, 0x00)) {
        At<void*>(list, 0x00) = At<void*>(node, 0x00);
    }
    if (node == At<void*>(list, 0x04)) {
        // One dereference, not two. The original spells this branch as
        // `mov edx,[ecx+4]; cmp eax,edx; jne; mov edx,[edx+4]`, and inside the
        // branch edx *is* node -- the comparison just proved it -- so `[edx+4]`
        // is node->prev and nothing more. Reading it as node->prev->prev walks
        // one link too far, and on a list of one element node->prev is null:
        // the second step reads 0x00000004. That is how the audio mixer died,
        // through MoveVoiceToIdle_81c14f taking the last voice off a list.
        At<void*>(list, 0x04) = At<void*>(node, 0x04);
    }
    void* const prev = At<void*>(node, 0x04);
    if (prev != nullptr) {
        At<void*>(prev, 0x00) = At<void*>(node, 0x00);
    }
    void* const next = At<void*>(node, 0x00);
    if (next != nullptr) {
        At<void*>(next, 0x04) = At<void*>(node, 0x04);
    }
    At<unsigned>(list, 0x08) -= 1u;
}

// 0x00825AFC. Stores the argument into the global pointer at 0x0090C700
// and answers 0. cdecl, one stack argument.
int SetTablePointer_825afc(void* value) {
    audio::SoundProfileState().copyCallback =
        reinterpret_cast<audio::CodecCopyCallback>(value);
    return 0;
}

// 0x0082644A. Zeroes eight floats (32 bytes) at the argument -- written
// out one field at a time, as the original's eight `fldz`/`fstp` pairs do,
// rather than as a loop.
void ZeroFloats8_82644a(void* target) {
    At<float>(target, 0x00) = 0.0f;
    At<float>(target, 0x04) = 0.0f;
    At<float>(target, 0x08) = 0.0f;
    At<float>(target, 0x0c) = 0.0f;
    At<float>(target, 0x10) = 0.0f;
    At<float>(target, 0x14) = 0.0f;
    At<float>(target, 0x18) = 0.0f;
    At<float>(target, 0x1c) = 0.0f;
}

}  // namespace nfs::sweep11

NFS_BIND_CODE(0x00821c0c, nfs::sweep11::ListUnlink_821c0c);
NFS_DIAGNOSTIC_CODE(0x00821c0c, nfs::sweep11::ListUnlink_821c0c);
NFS_BIND_CODE(0x00825afc, nfs::sweep11::SetTablePointer_825afc);
NFS_DIAGNOSTIC_CODE(0x00825afc, nfs::sweep11::SetTablePointer_825afc);
NFS_BIND_CODE(0x0082644a, nfs::sweep11::ZeroFloats8_82644a);
NFS_DIAGNOSTIC_CODE(0x0082644a, nfs::sweep11::ZeroFloats8_82644a);
