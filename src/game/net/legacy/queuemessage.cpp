#include "game/net/rooms/request_storage.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/accounts/persona_record_cache.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "core/opaque.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::net {

void NFS_THISCALL DrainList_793b50(void* self);
void NFS_THISCALL FreeField_790750(void* self);
}  // namespace nfs::net
namespace nfs::straight {
void NFS_THISCALL ZeroHeader_78e7d0(void* self);
}  // namespace nfs::straight



// Band F: 0x00795610.

namespace nfs::net {
namespace {

inline const char* Literal(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

constexpr auto kTextName = NFS_DATA_LOCATION(rdata_008B6E6C);   // "TEXT"
constexpr auto kTextValue = NFS_DATA_LOCATION(rdata_008B6E7C, 0x8);  // "42"
constexpr auto kAttrName = NFS_DATA_LOCATION(rdata_008B6E64);   // "ATTR"

// The two words the body works between: the critical section at 0x009B441C
// and the outstanding-work counter at 0x009B4438. The same pair is taken and
// stepped by the bodies in net/getsingleton.cpp, which is where the object at
// 0x009B57D8 that 0x00794F80 answers is described.
constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);

// The line the node carries. Thirty-two bytes of frame, and the same thirty-two
// handed to both writers as their capacity.
constexpr int kLineBytes = 0x20;

// The tag and the flags, both literals of the original and neither of them a
// name this pass can read. 0x6D657367 lies in memory as "gsem"; 0x000800A0 is
// the bitmask the second writer spells out as letters.
constexpr unsigned kTag = 0x6d657367u;
constexpr int kAttrFlags = 0x000800a0;

// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.

// 0x0083ACD0 -- cdecl, four stack words. Ours: nfs::net::BinaryParameter::WriteFlagLetters.

// 0x007EC1BD / 0x007EC1C8 -- ours: SystemMutex::Lock and SystemMutex::Unlock.
// thiscall, no stack argument; the section itself is four bytes into the
// object, which is why the address that goes in ecx is the object and not the
// section.
using GuardFn = void NFS_THISCALL(void* self);

// 0x0089009C / 0x008900A0 -- the import slots the game's own table names
// InterlockedIncrement and InterlockedDecrement.
using InterlockedFn = long NFS_STDCALL(long* counter);

// 0x00794F80 -- ours: ::nfs::net::LobbyCore::Global. No argument, and the
// answer is the registry object the node is filed with.

// PendingRequestList::AllocateAndLink returns the request handle or -2.

}  // namespace

// ---------------------------------------------------------------------------
// 0x00795610 -- build the fixed parameter line and file one node under it.
//
// cdecl and no arguments at all: nothing above the entry esp is ever read, the
// frame is the `sub esp,0x20` of the prologue and the one `push esi` behind
// it, and the `ret` at 0x007956C4 is bare. The single caller confirms it --
// 0x0079AB27 calls 0x0079A9E0, moves its answer into ecx and calls straight in
// (0x0079AB2C), but ecx is dead here: the first thing the body does with it is
// write the guard's address into it at 0x00795614. The answer is the node's
// identifier, carried in esi across the unlock and moved back into eax at
// 0x007956BE.
//
// The line is thirty-two bytes of frame and is cleared before anything is
// written into it. The original clears it in MSVC's unaligned pattern -- a byte
// at +0, seven dwords at +1, +5, +9, +0xD, +0x11, +0x15, +0x19, a word at +0x1D
// and a byte at +0x1F -- which covers the whole thirty-two and is nothing but
// how the compiler spelled the zeroing, so it is written here as one fill.
//
// Two writers then fill it, in this order and both at capacity thirty-two:
// TEXT gets the string "42" at 0x008B6E84 (0x00795666), and ATTR gets the
// letters of 0x000800A0 (0x0079567C). Neither answer is looked at.
//
// The node is filed with the registry object 0x00794F80 answers, and the seven
// words the original pushes are, bottom-first at 0x00795684 through 0x00795696:
// the tag, the line, the callback at 0x00794FF0, and four zeroes. The last of
// those is the end the splice goes on -- zero, so the node is appended after
// the tail.
//
// The whole of it runs inside the section at 0x009B441C with the counter at
// 0x009B4438 held up, and both are released in the mirrored order the original
// uses: the counter first (0x007956AE), the section after (0x007956B9).
int NFS_THISCALL QueueMessageNode_795610(void* /*self*/) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));

    char line[kLineBytes];
    ::nfs::FillBlock(line, 0u, static_cast<unsigned>(kLineBytes));

    ::nfs::net::PutEscapedParameter(line, kLineBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kTextName)),
                                            Literal(NFS_LOCATION_ADDRESS(kTextValue)));
    ::nfs::net::BinaryParameter::WriteFlagLetters(line, kLineBytes,
                                           Literal(NFS_LOCATION_ADDRESS(kAttrName)), kAttrFlags);

    void* const registry = ::nfs::net::LobbyCore::Global();
    const int filed = ::nfs::net::PendingRequestList::AllocateAndLink(
        registry, kTag, line,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, 0u, 0u, 0);

    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));

    return filed;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00795610, nfs::net::QueueMessageNode_795610);
NFS_DIAGNOSTIC_CODE(0x00795610, nfs::net::QueueMessageNode_795610);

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

// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace

// 0x0083A980: cdecl, four words -- puts a named integer into a text.
// 0x0083C880: cdecl, four words -- puts a named string into a text.

// 0x00652B00: cdecl, one word -- operator delete.
using Delete793000Fn = void (void* block);
// 0x00652B00 answers in eax; the named seat drops it.
using Delete652b00Fn = void*(void* block);

// Takes a node out of its ring.
void Unlink_793000(void* node) {
    void* const next = At<void*>(node, 0x0);
    void* const previous = At<void*>(node, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
}

// 0x007946A0, 163 bytes. Destructor: resets the lobby (0x00793B50),
// clears the member at +0x08 (first byte, word +0x228) and resets its two
// halves at +0x18 and +0x178 (0x0078E7D0), clears byte +0x22C, frees the
// heap block at +0x230 (0x004655F0) and clears it, destroys the member
// (0x00527F80) and frees every node of the ring at +0x00 (0x00652B00).
// The EH frame covers only the member. Thiscall, bare `ret`.
void NFS_THISCALL Destroy_7946a0(void* self) {
    auto* const obj = static_cast<PersonaRecordCache::Storage*>(self);
    ::nfs::Named<Plain7906b0Fn>(&::nfs::net::DrainList_793b50)(self);
    char* const member = static_cast<char*>(self) + 0x08;
    obj->field_08 = 0u;
    obj->field_228 = 0u;
    ::nfs::Named<Plain7906b0Fn>(&::nfs::straight::ZeroHeader_78e7d0)(member + 0x10);
    ::nfs::Named<Plain7906b0Fn>(&::nfs::straight::ZeroHeader_78e7d0)(member + 0x170);
    void* const block = obj->field_230;
    obj->field_22c = 0u;
    ::nfs::Named<Delete793000Fn>(&::nfs::memory::HeapFree)(block);
    obj->field_230 = nullptr;
    while (obj->links_00.next != self) {
        void* const node = obj->links_00.next;
        Unlink_793000(node);
        ::nfs::memory::runtime::Release(node);
    }
}
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.

// 0x0083ACD0: cdecl, four words -- puts a named hexadecimal field.
// 0x00793340: thiscall, `ret 0x1c` -- queues a request.

// 0x007956D0, 157 bytes. Queues a 'mesg' request for an entry: a zeroed
// 0x80-byte text (one byte, 31 words, a word and a byte) with the integer
// field 0x008B6E6C (+0x08), the string field 0x0089E98C (+0x0C) and the
// hexadecimal field 0x008B6E64 = 0x08010020, handed with the callback
// 0x00794FF0 to 0x00793340 on the lobby (0x00794F80). Answers what the
// queue answered (0x007958A8 reads it). ecx is not read. Stdcall,
// `ret 0x4`.
int NFS_THISCALL QueueMessage_7956d0(void* /*self*/, char* entry) {
    alignas(4) char text[0x80];
    text[0] = 0;
    ::nfs::FillWords(text + 1, 0u, 0x1fu);
    text[0x7d] = 0;
    text[0x7e] = 0;
    text[0x7f] = 0;
    ::nfs::net::ParameterTextEditor::PutInteger(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6E6C)),
        At<int>(entry, 0x08));
    ::nfs::net::PutEscapedParameter(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_0089E98C)), entry + 0xc);
    ::nfs::net::BinaryParameter::WriteFlagLetters(
        text, __builtin_bit_cast(int, 0x80u), reinterpret_cast<const char*>(NFS_AT(rdata_008B6E64)),
        __builtin_bit_cast(int, 0x08010020u));
    char* const lobby = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global());
    return ::nfs::net::PendingRequestList::AllocateAndLink(lobby, 0x6d657367u, text,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest),
        nullptr, 0u, 0u, 0);
}

// 0x00795880, 100 bytes. Flushes the ring of entries at +0x08: with the
// lobby's +0x4C set for the duration, queues each first entry
// (0x007956D0), keeping the last positive answer (else -1), then unlinks
// the ring's first node and, when non-null, destroys it (0x00790750) and
// frees it. Answers that kept value. Thiscall, bare `ret`.
int NFS_THISCALL Flush_795880(void* self) {
    At<unsigned char>(::nfs::net::LobbyCore::Global(), 0x4c) = 1u;
    char* const ring = static_cast<char*>(self) + 0x08;
    int kept = -1;
    for (void* node = At<void*>(ring, 0x0); node != ring;
         node = At<void*>(ring, 0x0)) {
        const int answer = ::nfs::Named<decltype(QueueMessage_7956d0)>(&::nfs::net::QueueMessage_7956d0)(nullptr, static_cast<char*>(node));
        if (answer > 0) {
            kept = answer;
        }
        Unlink_793000(At<void*>(ring, 0x0));
        if (node != nullptr) {
            ::nfs::Named<Plain7906b0Fn>(&::nfs::net::FreeField_790750)(node);
            ::nfs::memory::runtime::Release(node);
        }
    }
    At<unsigned char>(::nfs::net::LobbyCore::Global(), 0x4c) = 0u;
    return kept;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007946a0, nfs::net::Destroy_7946a0);
NFS_DIAGNOSTIC_CODE(0x007946a0, nfs::net::Destroy_7946a0);
NFS_BIND_CODE(0x007956d0, nfs::net::QueueMessage_7956d0);
NFS_DIAGNOSTIC_CODE(0x007956d0, nfs::net::QueueMessage_7956d0);
NFS_BIND_CODE(0x00795880, nfs::net::Flush_795880);
NFS_DIAGNOSTIC_CODE(0x00795880, nfs::net::Flush_795880);
