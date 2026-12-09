#include "game/net/rooms/request_storage.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/chat/pans_channel_answers.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/sessions/channel_classification.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int FormatLine_83c9b0(char* buffer, int room, const char* format, ...);
}  // namespace nfs::net
namespace nfs::sweep04 {
void NFS_THISCALL ResetTableUsingSingleton_795060(void* self);
}  // namespace nfs::sweep04



// Three more bodies of the family src/game/net/chat/panschannels.cpp describes: the
// request list whose owner the singleton 0x00794F80 answers, the ring at
// owner + 0x30 with its one-entry cache at +0x40, and the 'pans' tag
// (0x736E6170) posted through 0x00793340.
//
//   0x007976F0, 655 bytes -- thiscall, `ret 0xC` at 0x007977B6, 0x00797827,
//                            0x0079786E, 0x0079795C and 0x0079797C: three
//                            stack arguments. Opens the pair of channels that
//                            one index answers to and posts two requests.
//   0x00797C00, 436 bytes -- thiscall, `ret 0x10` at 0x00797C8C, 0x00797CFE,
//                            0x00797D3A and 0x00797DB1: four stack arguments.
//                            One channel of the 0x1B/0x1F/0x23 set, one post.
//   0x00798040, 546 bytes -- thiscall, `ret 0x10` at 0x007980CF, 0x0079817A,
//                            0x007981B6 and 0x0079825F: four stack arguments.
//                            The same for the 0x0E/0x12/0x16 set.
//
// What they share with the two in panschannels.cpp and with each other:
//
//  * The whole body runs between one take and one drop of the guard four
//    bytes into 0x009B441C (0x007EC1BD takes it, 0x007EC1C8 drops it) and the
//    counter at 0x009B4438 (InterlockedIncrement / InterlockedDecrement).
//    Every exit drops both, in that order.
//  * A 'pans' request already standing whose word at +0x20 is not -1 ends the
//    body with -1 before anything is done. A tag that is not on the list at
//    all is not the same thing: the empty ring and the exhausted walk both go
//    straight on to the work.
//  * A channel is turned into a group by 0x0078B8C0 -- a table of ranges,
//    cdecl, two stack words, bare `ret`, answering -1 for a channel no range
//    holds -- and the slot for that group is filled if it is still empty:
//    0x00844A50 takes an entry out of the session at owner + 0x38 and
//    0x0083E3E0 puts 0x0078B8B0 into it. A take that answers null ends the
//    body: 0x00795060 empties the table and the answer is -1.
//  * The request text is formatted by 0x0083C9B0 into a local of 0x40 bytes
//    and posted under the 'pans' tag with 0x00795180 as its callback.
//
// Where they part is the slot bias, the flag byte and how many channels each
// opens -- the table below each body says which.
//
// The local buffer is cleared by the original as a byte, fifteen words, a word
// and a byte: 0x40 bytes in one `rep stos`. It is cleared here as sixteen
// words -- the same span in the same instruction. A loop or an initialiser
// would become a call to memset, which the original does not make.
//
// Every one of the nine functions these bodies call is reached by address:
// the original calls them by address, and several of them are ours, so what
// stands at the address is what must run.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline void ZeroWords(void* destination, unsigned words) {
    void* to = destination;
    unsigned count = words;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(count), "+a"(value)
                         :
                         : "memory");
}

using SectionFn = void NFS_THISCALL(void* guard);
using InterlockedFn = long NFS_STDCALL(long* counter);

// 0x0083E3E0 -- cdecl, four stack words.
// 0x0083C9B0 -- cdecl, variadic.
using FormatFn = int(char* buffer, int room, const char* format, ...);
// 0x00793340 -- thiscall, seven stack words, `ret 0x1C`.
// 0x00795060 -- thiscall, no stack words, `ret`.
using ResetFn = void NFS_THISCALL(void* self);

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);
constexpr unsigned kTag = 0x736e6170u;  // 'pans'

void Take() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
}

void Drop() {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

void* RequestOwner() { return ::nfs::net::LobbyCore::Global(); }

// The cache at +0x40 is looked at first and the ring after. The answer is the
// standing request's word at +0x20, and -1 when there is none -- which is the
// same answer a standing request that has not been given one yet gives, and
// the original does not tell them apart either.
int StandingHandle() {
    void* const owner = RequestOwner();
    void* const cached = At<void*>(owner, 0x40);
    if (cached != nullptr && At<unsigned>(cached, 0x08) == kTag) {
        return At<int>(cached, 0x20);
    }
    void* const head = Offset(owner, 0x30);
    void* node = At<void*>(head, 0x00);
    while (node != head) {
        if (At<unsigned>(node, 0x08) == kTag) {
            return At<int>(node, 0x20);
        }
        node = At<void*>(node, 0x00);
    }
    return -1;
}

int GroupOf(int channel, int kind) {
    return ClassifySessionChannel(channel, kind);
}

// The slot for a group, at `self + group * 4 + Bias`. False means the session
// had no entry to give: the caller empties the table and answers -1.
bool EnsureEntry(void* self, int group, int bias) {
    const unsigned slot = static_cast<unsigned>(group * 4 + bias);
    if (At<void*>(self, slot) != nullptr) {
        return true;
    }
    void* const entry = ::nfs::net::PansChannelAnswers::Attach(
        At<void*>(RequestOwner(), 0x38), group,
        self);
    ::nfs::StoreWord(self, slot, entry);
    if (entry == nullptr) {
        return false;
    }
    ::nfs::net::FilteredList::SetSort(entry, nullptr, nullptr,
        &::nfs::net::FilteredList::CompareLeadingWordDescending);
    return true;
}

int Post(void* self, char* message, unsigned first, unsigned second) {
    return ::nfs::net::PendingRequestList::AllocateAndLink(
        RequestOwner(), kTag, message, CodeAddress(0x00795180u), self, first, second, 0u);
}

}  // namespace

// 0x007976F0. One index between 1 and 0x27 stands for two channels -- kind 0
// and kind 1 of the same index -- and both are opened before either is asked
// for. Slots at `this + group * 4 - 0x10`, flags at `this + group + 0x83`.
//
// Both flags already raised is the one exit that answers 0: there is nothing
// left to ask for. Otherwise both requests go out, whatever either flag says.
//
// The byte at owner + 0x4C is raised while the two posts are made and lowered
// on every way out of them: 0x00793340 reads it and carries it into every node
// it builds. A first post that fails lowers it and answers -1 without asking
// 0x00793220 to drop anything -- there is nothing yet to drop. A second post
// that fails drops the first post's identifier and answers the failure.
int NFS_THISCALL OpenChannelPair_7976f0(void* self, int index, unsigned first,
                                        unsigned second) {
    Take();
    if (index < 1 || index > 0x27) {
        Drop();
        return -1;
    }
    if (StandingHandle() != -1) {
        Drop();
        return -1;
    }

    const int low = GroupOf(index, 0);
    if (!EnsureEntry(self, low, -0x10)) {
        ::nfs::Named<ResetFn>(&::nfs::sweep04::ResetTableUsingSingleton_795060)(self);
        Drop();
        return -1;
    }
    const int high = GroupOf(index, 1);
    if (!EnsureEntry(self, high, -0x10)) {
        ::nfs::Named<ResetFn>(&::nfs::sweep04::ResetTableUsingSingleton_795060)(self);
        Drop();
        return -1;
    }

    if (At<unsigned char>(self, static_cast<unsigned>(low) + 0x83) == 1 &&
        At<unsigned char>(self, static_cast<unsigned>(high) + 0x83) == 1) {
        Drop();
        return 0;
    }

    char message[0x40];
    ZeroWords(message, 0x10u);

    At<unsigned char>(RequestOwner(), 0x4c) = 1;
    ::nfs::Named<FormatFn>(&::nfs::net::FormatLine_83c9b0)(
        message, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008B6F34)), index, high);
    const int posted = Post(self, message, 0u, 0u);
    if (posted < 0) {
        At<unsigned char>(RequestOwner(), 0x4c) = 0;
        Drop();
        return -1;
    }

    message[0] = '\0';
    ::nfs::Named<FormatFn>(&::nfs::net::FormatLine_83c9b0)(
        message, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008B6F10)), index, low);
    const int answer = Post(self, message, first, second);
    if (answer < 0) {
        ::nfs::net::PendingRequestList::Cancel(
            RequestOwner(), static_cast<unsigned>(posted));
    }
    At<unsigned char>(RequestOwner(), 0x4c) = 0;
    Drop();
    return answer;
}

// 0x00797C00. The first two arguments name one channel of the kind-4 set:
// index 0, 1 and 2 answer 0x1B, 0x1F and 0x23, and anything else leaves the
// channel at -1, which 0x0078B8C0 turns into group -1 in its turn. Slot at
// `this + group * 4 - 0x10`, flag at `this + group + 0x83`; a flag already
// raised answers 0 with nothing posted.
//
// Unlike 0x007976F0 this one does not touch the byte at owner + 0x4C and does
// not look at what the post answered: whatever 0x00793340 gave back is the
// answer, negative or not.
int NFS_THISCALL OpenChannel_797c00(void* self, int index, int kind,
                                    unsigned first, unsigned second) {
    Take();
    if (StandingHandle() != -1) {
        Drop();
        return -1;
    }

    int channel = -1;
    if (kind == 4) {
        if (index == 0) {
            channel = 0x1b;
        } else if (index == 1) {
            channel = 0x1f;
        } else if (index == 2) {
            channel = 0x23;
        }
    }

    const int group = GroupOf(channel, kind);
    if (!EnsureEntry(self, group, -0x10)) {
        ::nfs::Named<ResetFn>(&::nfs::sweep04::ResetTableUsingSingleton_795060)(self);
        Drop();
        return -1;
    }

    if (At<unsigned char>(self, static_cast<unsigned>(group) + 0x83) == 1) {
        Drop();
        return 0;
    }

    char message[0x40];
    ZeroWords(message, 0x10u);
    ::nfs::Named<FormatFn>(&::nfs::net::FormatLine_83c9b0)(
        message, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008B6F54)), channel,
        group);

    const int answer = Post(self, message, first, second);
    Drop();
    return answer;
}

namespace {

// The kind-4 branch of 0x0078B8C0, written out where MSVC inlined it twice in
// 0x00798040. It is the same answer the call gives -- the channel there is
// either one of the three of the kind-2 set or -1, and -1 falls out of every
// range on both sides -- so the two are one value; the original computes it
// three times and this body computes it once.
int GroupOfKindTwo(int channel) {
    if (channel >= 0x0e && channel <= 0x11) {
        return 0x0b;
    }
    if (channel >= 0x12 && channel <= 0x15) {
        return 0x0c;
    }
    if (channel >= 0x16 && channel <= 0x1a) {
        return 0x0d;
    }
    return -1;
}

}  // namespace

// 0x00798040. The same body as 0x00797C00 with the kind-2 set: index 0, 1 and
// 2 answer channels 0x0E, 0x12 and 0x16, the slot stands at
// `this + group * 4 + 4` and the flag at `this + group + 0x88`.
int NFS_THISCALL OpenChannel_798040(void* self, int index, int kind,
                                    unsigned first, unsigned second) {
    Take();
    if (StandingHandle() != -1) {
        Drop();
        return -1;
    }

    int channel = -1;
    if (kind == 2) {
        if (index == 0) {
            channel = 0x0e;
        } else if (index == 1) {
            channel = 0x12;
        } else if (index == 2) {
            channel = 0x16;
        }
    }

    const int group = GroupOf(channel, kind);
    if (!EnsureEntry(self, GroupOfKindTwo(channel), 4)) {
        ::nfs::Named<ResetFn>(&::nfs::sweep04::ResetTableUsingSingleton_795060)(self);
        Drop();
        return -1;
    }

    if (At<unsigned char>(self, static_cast<unsigned>(group) + 0x88) == 1) {
        Drop();
        return 0;
    }

    char message[0x40];
    ZeroWords(message, 0x10u);
    ::nfs::Named<FormatFn>(&::nfs::net::FormatLine_83c9b0)(
        message, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008B6F10)), channel,
        GroupOfKindTwo(channel));

    const int answer = Post(self, message, first, second);
    Drop();
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007976f0, nfs::net::OpenChannelPair_7976f0);
NFS_DIAGNOSTIC_CODE(0x007976f0, nfs::net::OpenChannelPair_7976f0);
NFS_BIND_CODE(0x00797c00, nfs::net::OpenChannel_797c00);
NFS_DIAGNOSTIC_CODE(0x00797c00, nfs::net::OpenChannel_797c00);
NFS_BIND_CODE(0x00798040, nfs::net::OpenChannel_798040);
NFS_DIAGNOSTIC_CODE(0x00798040, nfs::net::OpenChannel_798040);
