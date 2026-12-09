#include "core/hook.h"
#include "core/original.h"

// The entry list of an event record that EventBroadcast
// (audio/eventbroadcast.cpp) fills through AddEntry: a count byte at +0xF
// and twelve-byte entries from +0x14.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0082E820, 43 bytes. The three words of the entry are copied, in order,
// to the slot the count names, and the count grows by one (unchecked, as a
// byte). Cdecl, bare `ret`; eax keeps the record, which the caller does
// not read.
void* AddEntry_82e820(void* record, const unsigned* entry) {
    unsigned* const slot = &At<unsigned>(
        record, 0x14u + At<unsigned char>(record, 0xf) * 0xcu);
    slot[0] = entry[0];
    slot[1] = entry[1];
    slot[2] = entry[2];
    ++At<unsigned char>(record, 0xf);
    return record;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082e820, nfs::audio::AddEntry_82e820);
NFS_DIAGNOSTIC_CODE(0x0082e820, nfs::audio::AddEntry_82e820);
