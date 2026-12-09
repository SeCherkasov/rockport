#include "core/hook.h"
#include "core/original.h"

// Three more unreferenced leaves of the AEMS audio library. Belongs next to
// audio/aemsleaves.cpp and audio/aemsleaves2.cpp.

namespace nfs::audio {

// 0x0081EF65, 10 bytes. Clears the word its argument points at and answers
// 0. Cdecl, one word, `ret`.
int ClearWord_81ef65(unsigned* word) {
    *word = 0u;
    return 0;
}

// 0x00820D4C, 9 bytes. Stores its one word at +0x00 of `this`; the word
// stays in eax. Thiscall, one word, `ret 0x4`.
unsigned NFS_THISCALL StoreWord_820d4c(unsigned* self, unsigned word) {
    *self = word;
    return word;
}

// 0x00820D6C, 11 bytes. Takes the head off the singly linked list whose
// head word is `this`: the next link (+0x00 of the node) becomes the head.
// An empty list stays empty. Answers the node taken (or 0). Thiscall, no
// stack words, `ret`.
void* NFS_THISCALL PopHead_820d6c(void** self) {
    void* const head = *self;
    if (head != nullptr) {
        *self = *static_cast<void**>(head);
    }
    return head;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081ef65, nfs::audio::ClearWord_81ef65);
NFS_DIAGNOSTIC_CODE(0x0081ef65, nfs::audio::ClearWord_81ef65);
NFS_BIND_CODE(0x00820d4c, nfs::audio::StoreWord_820d4c);
NFS_DIAGNOSTIC_CODE(0x00820d4c, nfs::audio::StoreWord_820d4c);
NFS_BIND_CODE(0x00820d6c, nfs::audio::PopHead_820d6c);
NFS_DIAGNOSTIC_CODE(0x00820d6c, nfs::audio::PopHead_820d6c);
