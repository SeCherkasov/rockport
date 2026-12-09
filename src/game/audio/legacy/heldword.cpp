#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// ReadHeldWord, zEAXSound2.obj.

// Twenty-four copies of one getter, and nothing tells them apart: the object
// holds another at +0x00, and if it is there its second word is read out
// through 0x008311AA -- eleven bytes that put `[ecx+0x04]` into the word the
// caller points at and answer with zero.
//
// The answer of this one is that word, not the zero: the original leaves the
// local it passed by address in eax. An object that is not there answers with
// the zero the local was set to.

namespace nfs::audio {
namespace {

using ReadFn = unsigned NFS_THISCALL(void*, unsigned*);

}  // namespace

int NFS_THISCALL ReadHeldWord(void* self) {
    unsigned answer = 0;
    void* const held = *reinterpret_cast<void**>(self);
    if (held != nullptr) {
        MessageBankNodeLists::ReadReferenceCount(held, &answer);
    }
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ac6a0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004ac6a0, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004aced0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004aced0, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004ad860, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004ad860, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004adbf0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004adbf0, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004adf80, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004adf80, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d2f20, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d2f20, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d33d0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d33d0, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d36e0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d36e0, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d3a20, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d3a20, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d3d90, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d3d90, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d4140, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d4140, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d4500, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d4500, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d4c70, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d4c70, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d4f60, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d4f60, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d5230, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d5230, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d5550, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d5550, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d6780, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d6780, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d6a90, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d6a90, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d6d10, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d6d10, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d72a0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d72a0, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d7b90, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d7b90, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d7ec0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d7ec0, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d8160, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d8160, nfs::audio::ReadHeldWord);
NFS_BIND_CODE(0x004d86e0, nfs::audio::ReadHeldWord);
NFS_DIAGNOSTIC_CODE(0x004d86e0, nfs::audio::ReadHeldWord);
