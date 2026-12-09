#include "game/audio/channels/channel_entry_selection.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// The weight of a sub-record kind read through a pointer to it (belongs
// next to audio/csisbanks.cpp, whose 0x008335D2 it calls, and
// audio/channelorder.cpp, which calls 0x008335D2 directly). No caller or
// reference in the image.

namespace nfs::audio {
namespace {

// 0x008335D2 -- Scale_8335d2 (audio/csisbanks.cpp): the low five bits of
// the code times the word its top three bits pick from 0x0090D250. Cdecl,
// one word; writes eax and ecx, never edx.

}  // namespace

// 0x008335E8, 15 bytes. Hands the byte `*code` to 0x008335D2 and answers
// what it answers. Cdecl, one word, bare `ret`. The original touches only
// eax and ecx (`pop ecx` drops the pushed byte), and so does its callee;
// edx is kept for the caller, as the callee's thunk keeps it.
unsigned WeightAt_8335e8Body(const unsigned char* code) {
    return ChannelEntrySelection::Weight(*code);
}

NFS_KEEP_EDX_CDECL_R(1, unsigned, WeightAt_8335e8, (const unsigned char*),
                     WeightAt_8335e8Body)

}  // namespace nfs::audio

NFS_BIND_CODE(0x008335e8, nfs::audio::WeightAt_8335e8);
NFS_DIAGNOSTIC_CODE(0x008335e8, nfs::audio::WeightAt_8335e8);
