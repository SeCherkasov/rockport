#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/text/locale_tags.h"
#include "game/net/sessions/pending_request.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



namespace nfs::net {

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

// 0x007969C0 and 0x00796AE0: one member twice, apart only in the key the
// name goes under ("MAIL" at 0x008B6EEC, "NAME" at 0x008B4CBC). Stdcall
// (name, first, second), `ret 0xc`. Under the lock at 0x009B441C and the
// critical section at 0x009B4438, an empty or missing name answers -1;
// otherwise a 0x100-byte request of key, FROM and LANG (the last two only
// when known) is queued on the service with the tag "tsol" and the handler
// at 0x00794FF0, and the queue's answer comes back.
using LockFn = void NFS_THISCALL(void* lock);
using SectionFn = void NFS_STDCALL(void* section);

template <auto Key>
int NFS_STDCALL QueueNamed_7969c0(const char* name, void* first,
                                  void* second) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ::nfs::platform::InterlockedIncrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
    if (name == nullptr || *name == '\0') {
        ::nfs::platform::InterlockedDecrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
        ::nfs::thread::SystemMutex::Unlock(
            reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
        return -1;
    }
    char text[0x100];
    text[0] = '\0';
    ::nfs::ZeroWordsBlock(text + 1, 0x3fu);
    text[0xfd] = '\0';
    text[0xfe] = '\0';
    text[0xff] = '\0';
    ::nfs::net::PutEscapedParameter(
        text, 0x100, reinterpret_cast<const char*>(Key.Address()), name);
    if (::nfs::text::LocaleTags::RegionOverrideOrDefault() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008B6DE0)),
            ::nfs::text::LocaleTags::RegionOverrideOrDefault());
    }
    if (::nfs::text::LocaleTags::Language() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008B6DD8)),
            ::nfs::text::LocaleTags::Language());
    }
    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(
        ::nfs::net::LobbyCore::Global(),
        0x6c6f7374u, text,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second), 0);
    ::nfs::platform::InterlockedDecrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    return answer;
}
// 0x00795180. Cdecl (unused, request, owner), bare `ret`: the answer to a
// channel-range query. While the request carries no error (+0x0C zero) its
// reply text at +0x10 gives three numbers, "CHAN", "START" and "RANGE"; the
// range lands in the owner's word table at +0x98 by channel, and a zero
// range also raises the owner's byte flag at +0x83 by channel and ends the
// pending service call. An erroneous request only ends that call. Ending
// it tells the callback at +0x18 (with its context at +0x1C), then
// releases the call held at +0x40 of the service singleton.
using ReplyNumberFn = int(const char* text, int fallback);
using PendingDoneFn = void(void* request, void* context);
namespace {

int ReplyNumber(void* request, unsigned key) {
    return ::nfs::Named<ReplyNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(
            At<const char*>(request, 0x10),
            reinterpret_cast<const char*>(key)),
        0);
}

void EndPending(void* request) {
    unsigned char* const service =
        reinterpret_cast<unsigned char*>(::nfs::net::LobbyCore::Global());
    void* const pending = At<void*>(service, 0x40);
    if (pending == nullptr) {
        return;
    }
    PendingDoneFn* const done = At<PendingDoneFn*>(pending, 0x18);
    if (done != nullptr) {
        done(request, At<void*>(pending, 0x1c));
    }
    void* const held = At<void*>(service, 0x40);
    if (held != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(held);
        ::nfs::memory::runtime::Release(held);
    }
    At<void*>(service, 0x40) = nullptr;
}

}  // namespace

void ChannelRangeReply_795180(void*, void* request, void* owner) {
    if (At<int>(request, 0xc) != 0) {
        EndPending(request);
        return;
    }
    const int channel = ReplyNumber(request, NFS_AT(rdata_008B6E20));  // "CHAN"
    ReplyNumber(request, NFS_AT(rdata_008B6E18));                      // "START"
    const int range = ReplyNumber(request, NFS_AT(rdata_008B6E10));    // "RANGE"
    if (range == 0) {
        At<unsigned char>(owner, 0x83 + channel) = 1;
        EndPending(request);
    }
    At<int>(owner, 0x98 + channel * 4) = range;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00796ae0, nfs::net::QueueNamed_7969c0<NFS_COPY_LOCATION(nameFieldToken)>);
NFS_DIAGNOSTIC_CODE(0x00796ae0, nfs::net::QueueNamed_7969c0<NFS_COPY_LOCATION(nameFieldToken)>);
NFS_BIND_CODE(0x00795180, nfs::net::ChannelRangeReply_795180);
NFS_DIAGNOSTIC_CODE(0x00795180, nfs::net::ChannelRangeReply_795180);
