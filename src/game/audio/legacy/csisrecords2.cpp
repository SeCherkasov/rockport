#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/csis_handle.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// The guarded body behind Guarded_831a2a (audio/csisrecords.cpp): a
// validated handle's listeners are told in turn.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00831696, 58 bytes. The handle pair is validated (0x00831304 with a
// second word of 0); a negative answer goes straight back. Otherwise the
// object it points at heads a chain of listeners: an empty chain answers
// -4, else each listener's function at +0x8 hears `event` and its word at
// +0xC, the chain followed through +0x0, and the validation's answer is
// returned. Cdecl, bare `ret`.
int Notify_831696(void* handle, void* event) {
    const int answer =
        ::nfs::audio::MessageBankDirectoryLookup::CheckEntryHandle(handle, 0u);
    if (answer < 0) {
        return answer;
    }
    auto* listener = static_cast<CsisListener*>(
        At<void*>(static_cast<CsisFunctionHandle*>(handle)->entry, 0x0));
    if (listener == nullptr) {
        return -4;
    }
    do {
        listener->notify(event, listener->context);
        listener = static_cast<CsisListener*>(listener->next);
    } while (listener != nullptr);
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00831696, nfs::audio::Notify_831696);
NFS_DIAGNOSTIC_CODE(0x00831696, nfs::audio::Notify_831696);
