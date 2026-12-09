#include "game/net/rooms/request_storage.h"
#include "game/net/containers/filtered_list.h"
#include "core/original_data/location.h"
#include "game/net/original_data/objects.h"
#include "game/net/chat/pans_channel_answers.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int FormatLine_83c9b0(char* buffer, int room, const char* format, ...);
}  // namespace nfs::net
namespace nfs::sweep04 {
void NFS_THISCALL ResetTableUsingSingleton_795060(void* self);
}  // namespace nfs::sweep04



// Two near-twin bodies that open a block of channels on the request list
// src/game/net/legacy/auxrequests.cpp describes: the ring at owner + 0x30 with its
// one-entry cache at +0x40, posted to through 0x00793340 on the singleton
// 0x00794F80 answers with.
//
//   0x00797980, 635 bytes -- channels 0x1B..0x27, groups 0x11/0x12/0x13,
//                            text 0x008B6F54 'INDEX=%d CHAN=%d START=0 RANGE=2'
//   0x00797DC0, 635 bytes -- channels 0x0E..0x1A, groups 0x0B/0x0C/0x0D,
//                            text 0x008B6F10 'INDEX=%d CHAN=%d START=0 RANGE=100'
//
// The two differ in nothing else: byte for byte, the only places they part are
// the eleven immediates above and the one string address. They are therefore
// one template with those as parameters, instantiated twice -- the shape
// `make twins` asks for.
//
// thiscall with two stack arguments, `ret 0x8` at 0x00797A0A, 0x00797B09 and
// 0x00797BDD. Neither argument is read anywhere in the body; they are in the
// signature because the operand of `ret` says they are on the stack.
//
// The whole body runs under two things taken together and dropped together:
// the critical section four bytes into 0x009B441C (0x007EC1BD takes it,
// 0x007EC1C8 drops it) and the counter at 0x009B4438, raised with
// InterlockedIncrement and lowered with InterlockedDecrement. All four exits
// drop both, in the same order.
//
// What it does:
//
//  1. If a request tagged 'pans' (0x736E6170) is already on the list -- the
//     cache at +0x40 is looked at first, the ring after -- and the word at
//     +0x20 of it is not -1, the answer is -1 and nothing is done. A tag that
//     is not there at all is not the same as one whose word is -1: the empty
//     ring and the exhausted walk both go straight on to the work without
//     testing anything.
//
//  2. Every channel in the range is turned into a group by the three-range
//     ladder GroupOf spells out, and the slot `this + group * 4 - 0x10` is
//     filled if it is still empty: 0x00844A50 takes an entry out of the
//     session at owner + 0x38 for that group, with 0x007950F0 as its function
//     and this object as its context, and 0x0083E3E0 puts 0x0078B8B0 into the
//     entry. A take that answers null ends the body: 0x00795060 empties the
//     table again and the answer is -1.
//
//  3. The byte at owner + 0x4C is raised to 1 -- 0x00793340 reads it and
//     carries it into every node it builds -- and each channel whose byte at
//     `this + group + 0x83` is not 1 gets a request posted for it: the text is
//     formatted into a local of 0x40 bytes by 0x0083C9B0 and posted under the
//     'pans' tag with 0x00795180 as its callback. The answer is the identifier
//     of the last request posted, or 0 if none was.
//
//     A post that answers a negative number ends the body: the byte goes back
//     to 0, the last identifier that did work is dropped by 0x00793220, and
//     the answer is -1. The identifier dropped there is the previous post's,
//     not the failed one -- the failed one has none.
//
// All nine functions this body calls are already ours, and every one of them
// is therefore reached by address rather than by name: the original calls them
// by address, and what stands at the address is what must run.
//
// The local buffer is cleared by the original as a byte, fifteen words, a word
// and a byte -- 0x40 bytes from its first to its last. It is cleared here as
// sixteen words, the same span in the same instruction; a loop or an
// initialiser would become a call to memset, which the original does not make.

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

// The guard, and the counter that goes with it.
using SectionFn = void NFS_THISCALL(void* guard);
using InterlockedFn = long NFS_STDCALL(long* counter);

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

// 0x00794F80 -- `ret`, cdecl, no arguments. The owner of the request list.
void* RequestOwner() { return ::nfs::net::LobbyCore::Global(); }

// 0x0083E3E0 -- cdecl, four stack words. Ours: nfs::net::FilteredList::SetSort.
// 0x0083C9B0 -- cdecl, variadic. Ours: nfs::net::FormatLine_83c9b0.
using FormatFn = int(char* buffer, int room, const char* format, ...);
// 0x00793340 -- thiscall, seven stack words, `ret 0x1C`.
// 0x00795060 -- thiscall, no stack words, `ret`.
using ResetFn = void NFS_THISCALL(void* self);

// The three-range ladder, written out the way MSVC inlined it at all four of
// its sites: a channel outside every range answers -1.
template <int Lo1, int Hi1, int G1, int Lo2, int Hi2, int G2, int Lo3, int Hi3,
          int G3>
int GroupOf(int channel) {
    if (channel >= Lo1 && channel <= Hi1) {
        return G1;
    }
    if (channel >= Lo2 && channel <= Hi2) {
        return G2;
    }
    if (channel >= Lo3 && channel <= Hi3) {
        return G3;
    }
    return -1;
}

template <int First, int Last, int Lo1, int Hi1, int G1, int Lo2, int Hi2,
          int G2, int Lo3, int Hi3, int G3, auto Format>
int OpenChannels(void* self) {
    Take();

    // Is a 'pans' request already standing?
    void* const owner = RequestOwner();
    bool standing = false;
    int held = -1;
    void* const cached = At<void*>(owner, 0x40);
    if (cached != nullptr && At<unsigned>(cached, 0x08) == kTag) {
        held = At<int>(cached, 0x20);
        standing = true;
    } else {
        void* const head = Offset(owner, 0x30);
        void* node = At<void*>(head, 0x00);
        while (node != head) {
            if (At<unsigned>(node, 0x08) == kTag) {
                held = At<int>(node, 0x20);
                standing = true;
                break;
            }
            node = At<void*>(node, 0x00);
        }
    }
    if (standing && held != -1) {
        Drop();
        return -1;
    }

    for (int channel = First; channel <= Last; ++channel) {
        const int group =
            GroupOf<Lo1, Hi1, G1, Lo2, Hi2, G2, Lo3, Hi3, G3>(channel);
        const unsigned slot = static_cast<unsigned>(group * 4 - 0x10);
        if (At<void*>(self, slot) != nullptr) {
            continue;
        }

        void* const entry = ::nfs::net::PansChannelAnswers::Attach(
            At<void*>(RequestOwner(), 0x38),
            GroupOf<Lo1, Hi1, G1, Lo2, Hi2, G2, Lo3, Hi3, G3>(channel),
            self);
        ::nfs::StoreWord(self, slot, entry);
        if (entry == nullptr) {
            ::nfs::Named<ResetFn>(&::nfs::sweep04::ResetTableUsingSingleton_795060)(self);
            Drop();
            return -1;
        }
        ::nfs::net::FilteredList::SetSort(entry, nullptr, nullptr,
            &::nfs::net::FilteredList::CompareLeadingWordDescending);
    }

    At<unsigned char>(RequestOwner(), 0x4c) = 1;

    char message[0x40];
    ZeroWords(message, 0x10u);

    int answer = 0;
    for (int channel = First; channel <= Last; ++channel) {
        const int group =
            GroupOf<Lo1, Hi1, G1, Lo2, Hi2, G2, Lo3, Hi3, G3>(channel);
        if (At<unsigned char>(self, static_cast<unsigned>(group) + 0x83) == 1) {
            continue;
        }

        message[0] = '\0';
        ::nfs::Named<FormatFn>(&::nfs::net::FormatLine_83c9b0)(
            message, 0x40, reinterpret_cast<const char*>(Format.Address()), channel,
            GroupOf<Lo1, Hi1, G1, Lo2, Hi2, G2, Lo3, Hi3, G3>(channel));

        const int posted = ::nfs::net::PendingRequestList::AllocateAndLink(RequestOwner(),
            kTag, message, CodeAddress(0x00795180u), self, 0u, 0u,
            0u);
        if (posted < 0) {
            At<unsigned char>(RequestOwner(), 0x4c) = 0;
            ::nfs::net::PendingRequestList::Cancel(
                RequestOwner(), static_cast<unsigned>(answer));
            Drop();
            return -1;
        }
        answer = posted;
    }

    At<unsigned char>(RequestOwner(), 0x4c) = 0;
    Drop();
    return answer;
}

}  // namespace

// The two arguments are on the stack because `ret 0x8` says so; nothing in
// either body reads them.
int NFS_THISCALL OpenChannels_797980(void* self, int first, int second) {
    (void)first;
    (void)second;
    return OpenChannels<0x1b, 0x27, 0x1b, 0x1e, 0x11, 0x1f, 0x22, 0x12, 0x23,
                        0x27, 0x13, NFS_COPY_LOCATION(rdata_008B6F54)>(self);
}

int NFS_THISCALL OpenChannels_797dc0(void* self, int first, int second) {
    (void)first;
    (void)second;
    return OpenChannels<0x0e, 0x1a, 0x0e, 0x11, 0x0b, 0x12, 0x15, 0x0c, 0x16,
                        0x1a, 0x0d, NFS_COPY_LOCATION(rdata_008B6F10)>(self);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00797980, nfs::net::OpenChannels_797980);
NFS_DIAGNOSTIC_CODE(0x00797980, nfs::net::OpenChannels_797980);
NFS_BIND_CODE(0x00797dc0, nfs::net::OpenChannels_797dc0);
NFS_DIAGNOSTIC_CODE(0x00797dc0, nfs::net::OpenChannels_797dc0);
