#include "game/init/build_locale_data.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
unsigned Turn_8495f0(void* session);
void* Lookup_837690(void* self, void* key);
void* Clear_848540(void* block);
using Clear_848540Fn = void*(void* block);
unsigned Retain_83e460(void* self, int raise);
void* Create_8476e0(void* allocate, void* release, const char* first, const char* second);
}
namespace nfs::sweep17 {
int SendMessage_838360(void* self, void* key, unsigned kind, void* done, void* context);
}

namespace nfs::net {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using DrainFn = unsigned(void* driver);
using NotifyFn = void(void* self, void* peer, unsigned mask, unsigned param);
using EventFn = void(void* self, int code, int zero, unsigned param);
using DoneFn = void(void* self, void* what, unsigned first, unsigned second);
using CreateFn = void*(void* allocate, void* release, const char* first, const char* second);
using ReleaseFn = void(void* self);
using RetainFn = unsigned(void* self, int raise);
using StoreTwoFn = void(void* object, unsigned first, unsigned second);
using ConfigureFn = void(void* handle, const char* name, int index,
                         const void* languages, int first, int second);
constexpr unsigned kFlagBit = 0x4000000u;
constexpr auto kUnknownText = NFS_DATA_LOCATION(unknownLowercaseText);
} // namespace

// The two completion paths are independent. The parked operation is sampled
// only after the timed record path and all its callbacks have finished.
struct RequestCompletionSession::PendingCompletion {
    RequestCompletionSession* self;

    void FinishTimedRecord() {
        const unsigned reached =
            ::nfs::Named<DrainFn>(&::nfs::net::Turn_8495f0)(At<void*>(self, 0x8));
        const unsigned mark = At<unsigned>(self, 0x68);
        At<unsigned>(self, 0x50) = reached;

        if (mark != 0 && reached > mark) {
            void* const key = reinterpret_cast<unsigned char*>(self) + 0x6c;
            void* const record = Lookup_837690(self, key);
            At<unsigned char>(self, 0x6c) = 0;
            At<unsigned>(self, 0x68) = 0;

            if (record != nullptr) {
                void* const peer = At<void*>(At<void*>(record, 0x0), 0x100);
                if (peer != nullptr) {
                    At<unsigned>(At<void*>(peer, 0x0), 0xf8) |= kFlagBit;

                    NotifyFn* const notify = At<NotifyFn*>(self, 0x58);
                    if (notify != nullptr) {
                        notify(self, peer, kFlagBit, At<unsigned>(self, 0x5c));
                        nfs::sweep17::SendMessage_838360(
                            self, At<void*>(peer, 0x0), 2u, nullptr, nullptr);
                    }

                    At<int>(self, 0x3c) = 1;
                    EventFn* const event = At<EventFn*>(self, 0x24);
                    if (event != nullptr) {
                        event(self, 5, 0, At<unsigned>(self, 0x20));
                    }
                }
                ::nfs::net::RequestCompletionSession::PublishUpdate(
                    static_cast<::nfs::net::RequestCompletionSession*>(self));
            }
        }
    }

    void CompleteParkedOperation() {
        void* const parked = At<void*>(self, 0xc4);
        if (parked == nullptr) {
            return;
        }

        DoneFn* const done = At<DoneFn*>(self, 0x2c);
        At<unsigned>(self, 0x10) = 0;
        if (done != nullptr) {
            done(self, parked, At<unsigned>(self, 0xc8), At<unsigned>(self, 0x28));
            At<void*>(self, 0x2c) = nullptr;
        }
        At<void*>(self, 0xc4) = nullptr;
    }
};

// 0x00839360: cdecl one word, no formal result, caller cleanup.
void RequestCompletionSession::FinishPending(RequestCompletionSession* self) {
    if (self == nullptr) return;
    PendingCompletion completion{self};
    completion.FinishTimedRecord();
    completion.CompleteParkedOperation();
}

// Opening owns no RAII cleanup: the original releases self only when handle
// creation fails. Later allocations and callback registrations keep their
// existing unchecked/fresh-read policy.
struct RequestCompletionSession::ServiceOpening {
    RequestCompletionSession* self;

    bool CreateHandleAndList(const char* first, const char* second) {
        At<unsigned>(self, 0x40) = reinterpret_cast<unsigned>(
            &DocumentPendingEntries::CompareEntries);

        void* const handle = ::nfs::Named<CreateFn>(&::nfs::net::Create_8476e0)(
            At<void*>(self, 0x0), At<void*>(self, 0x4), first, second);
        At<void*>(self, 0x8) = handle;
        At<unsigned>(self, 0x10) = 0xffffff93u;

        if (handle == nullptr) {
            At<ReleaseFn*>(self, 0x4)(self);
            return false;
        }

        void* const list = ::nfs::net::FilteredList::Create(5u, 5u, 0u);
        ::nfs::Named<RetainFn>(&::nfs::net::Retain_83e460)(list, 1);
        At<void*>(self, 0xcc) = list;
        return true;
    }

    void BindMessageCallbacks() {
        ::nfs::CodeAt<StoreTwoFn>(0x008487f0u)(
            At<void*>(self, 0x8), reinterpret_cast<unsigned>(&RequestCompletionSession::ReceiveChatMessage),
            reinterpret_cast<unsigned>(self));
        ::nfs::CodeAt<StoreTwoFn>(0x00848810u)(
            At<void*>(self, 0x8), CodeAddress(0x00839150u),
            reinterpret_cast<unsigned>(self));
        ::nfs::CodeAt<StoreTwoFn>(0x00848830u)(
            At<void*>(self, 0x8), CodeAddress(0x008380a0u),
            reinterpret_cast<unsigned>(self));
    }

    void ConfigureService() {
        const unsigned hundred = 0x64u;
        At<unsigned>(self, 0xac) = 0x3cu;
        At<unsigned>(self, 0xb0) = 0x5au;
        At<unsigned>(self, 0x90) = hundred;
        At<unsigned>(self, 0x94) = 0xau;
        At<unsigned>(self, 0x9c) = hundred;
        At<unsigned>(self, 0xa8) = 0xc8u;
        At<unsigned>(self, 0xb4) = 0x258u;
        At<unsigned>(self, 0xa0) = hundred;
        At<unsigned>(self, 0x98) = 0x32u;

        ::nfs::CodeAt<ConfigureFn>(0x008477d0u)(
            At<void*>(self, 0x8), reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kUnknownText)), -1,
            init::BuildLocale().languageEnglish, 1, 1);

        ::nfs::Named<::nfs::net::Clear_848540Fn>(&::nfs::net::Clear_848540)(At<void*>(self, 0x8));
    }
};

// 0x00839EB0: cdecl three words, full self/null pointer result, caller cleanup.
RequestCompletionSession* RequestCompletionSession::OpenService(
    RequestCompletionSession* self, const char* first, const char* second) {
    if (self == nullptr) return nullptr;
    ServiceOpening opening{self};
    if (!opening.CreateHandleAndList(first, second)) return nullptr;
    opening.BindMessageCallbacks();
    opening.ConfigureService();
    return self;
}

// 0x00839FD0: exactly D4 bytes are allocated/zeroed, not sizeof this prefix.
RequestCompletionSession* RequestCompletionSession::CreateDefault(void* first, void* second) {
    void* const block = ::nfs::memory::AllocateNetworkBlock(0xd4u);
    if (block != nullptr) {
        __builtin_memset(block, 0, 0xd4u);
        At<unsigned>(block, 0x0) = CodeAddress(0x0078af00u);
        At<unsigned>(block, 0x4) = reinterpret_cast<unsigned>(&::nfs::memory::HeapFree);
    }
    return OpenService(static_cast<RequestCompletionSession*>(block),
                       static_cast<const char*>(first), static_cast<const char*>(second));
}

// 0x0083A020: missing hooks are rejected before allocation; a failed block
// allocation still reaches OpenService(nullptr, ...), as in the default path.
RequestCompletionSession* RequestCompletionSession::CreateWithHooks(
    void* first, void* second, void* third, void* fourth) {
    if (first == nullptr) {
        return nullptr;
    }
    if (second == nullptr) {
        return nullptr;
    }

    void* const block = ::nfs::memory::AllocateNetworkBlock(0xd4u);
    if (block != nullptr) {
        __builtin_memset(block, 0, 0xd4u);
        At<void*>(block, 0x0) = first;
        At<void*>(block, 0x4) = second;
    }
    return OpenService(static_cast<RequestCompletionSession*>(block),
                       static_cast<const char*>(third), static_cast<const char*>(fourth));
}

// Restart captures the service/timeout after teardown but before publishing
// the pending state. The borrowed values survive until the eight-word begin.
struct RequestCompletionSession::SessionRestart {
    void* self;
    void* stream;
    void* extra;

    void ResetAndCapture() {
        ::nfs::net::RequestCompletionSession::TeardownRecords(
            static_cast<::nfs::net::RequestCompletionSession*>(self));

        stream = At<void*>(self, 0x8);
        extra = At<void*>(self, 0xac);

        At<unsigned>(self, 0x0c) = 0u;
        At<unsigned>(self, 0x38) = 1u;
        At<unsigned>(self, 0x4c) = 0u;
    }

    int Begin(void* second, void* third, void* fourth, void* fifth) const {
        using StartFn =
            int(void*, void*, void*, void*, void*, void*, const void*, void*);
        // Ours now (nfs::net::BeginSession_849200) -- CodeAt, not OriginalAt. The
        // signature is the same eight cdecl words; the fourth is the timeout in
        // seconds there and the seventh the callback.
        return ::nfs::CodeAt<StartFn>(0x00849200u)(
            stream, second, third, extra, fourth, fifth,
            reinterpret_cast<const void*>(
                &::nfs::net::RequestCompletionSession::HandleAuthenticationReply), self);
    }
};

// 0x0083A080: five explicit cdecl words, full int reply, caller cleanup.
int RequestCompletionSession::Restart(
    RequestCompletionSession* self, void* second, void* third, void* fourth, void* fifth) {
    if (self == nullptr) {
        return -3;
    }
    if (At<void*>(self, 0x8) == nullptr) {
        return -3;
    }

    SessionRestart restart{self};
    restart.ResetAndCapture();
    return restart.Begin(second, third, fourth, fifth);
}

} // namespace nfs::net

NFS_BIND_CODE(0x00839360, nfs::net::RequestCompletionSession::FinishPending);
NFS_DIAGNOSTIC_CODE(0x00839360, nfs::net::RequestCompletionSession::FinishPending);
NFS_BIND_CODE(0x00839eb0, nfs::net::RequestCompletionSession::OpenService);
NFS_DIAGNOSTIC_CODE(0x00839eb0, nfs::net::RequestCompletionSession::OpenService);
NFS_BIND_CODE(0x00839fd0, nfs::net::RequestCompletionSession::CreateDefault);
NFS_DIAGNOSTIC_CODE(0x00839fd0, nfs::net::RequestCompletionSession::CreateDefault);
NFS_BIND_CODE(0x0083a020, nfs::net::RequestCompletionSession::CreateWithHooks);
NFS_DIAGNOSTIC_CODE(0x0083a020, nfs::net::RequestCompletionSession::CreateWithHooks);

NFS_BIND_CODE(0x0083a080, nfs::net::RequestCompletionSession::Restart);
NFS_DIAGNOSTIC_CODE(0x0083a080, nfs::net::RequestCompletionSession::Restart);
