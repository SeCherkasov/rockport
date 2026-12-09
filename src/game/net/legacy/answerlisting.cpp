#include "game/net/sessions/pending_request.h"
#include "game/memory/runtime_memory.h"
#include "game/net/rooms/lobbycore.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// AnswerListing, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A thiscall body with no stack words and a bare `ret`.

}  // namespace
// 0x00652B00: cdecl, one word -- operator delete.
using Delete793000Fn = void* (void* block);
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.
// The request's own callback at +0x18: cdecl, two words.
using Done7950f0Fn = void(void* message, void* context);

// 0x007961B0, 108 bytes. The answer callback of a listing: when the
// answer's +0x0C is zero or 'magu', clears the context's 0x19D words at
// +0x08 and sets the first to -1; then the lobby's request in flight
// (+0x40), when present, gets its callback (+0x18, context +0x1C) when
// set, is destroyed and freed, and +0x40 is cleared. The first word is not
// read. Cdecl, bare `ret`.
void AnswerListing_7961b0(int /*kind*/, void* message, void* context) {
    const unsigned tag = At<unsigned>(message, 0x0c);
    if (tag == 0u || tag == 0x7567616du) {
        char* const list = static_cast<char*>(context) + 0x08;
        ::nfs::FillWords(list, 0u, 0x19du);
        At<int>(list, 0x00) = -1;
    }
    char* const lobby = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global());
    void* const request = At<void*>(lobby, 0x40);
    if (request == nullptr) {
        return;
    }
    Done7950f0Fn* const done = At<Done7950f0Fn*>(request, 0x18);
    if (done != nullptr) {
        done(message, At<void*>(request, 0x1c));
    }
    void* const node = At<void*>(lobby, 0x40);
    if (node != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(node);
        ::nfs::memory::runtime::Release(node);
    }
    At<void*>(lobby, 0x40) = nullptr;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007961b0, nfs::net::AnswerListing_7961b0);
NFS_DIAGNOSTIC_CODE(0x007961b0, nfs::net::AnswerListing_7961b0);
