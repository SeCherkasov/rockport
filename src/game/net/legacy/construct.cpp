#include "game/net/original_data/presence_text_records.h"
#include "game/net/rooms/request_storage.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/runtime/exit_registry.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/online/session_status.h"
#include "game/containers/linked_list.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/thread/system_mutex.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/accounts/persona_record_cache.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* Lookup_837690(void* self, void* key);;
using Lookup_837690Fn = void*(void* self, void* key);;
void* NFS_THISCALL Construct_51a2f0(void* self);;
using Construct_51a2f0Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::net

namespace nfs::sweep49 {
char* ReadNews_843fa0(void* parser, void* out);;
using ReadNews_843fa0Fn = char*(void* parser, void* out);;
}  // namespace nfs::sweep49

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Turn_78d5a0(void* self);
void RewriteActionLine_842cf0(void* buffer, int index);
}  // namespace nfs::audio
namespace nfs::net {
void DropCallback_837090(void* stream);
void NFS_THISCALL Load_78d4f0(void* self);
void NFS_THISCALL Save_78d430(void* self);
void ParseForm_8438f0(void* document, void* record);
}  // namespace nfs::net
namespace nfs::sweep49 {
}  // namespace nfs::sweep49



// Complete, Construct, Receive, Refresh and others, EA library unit 00.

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
// 0x00837090: cdecl, one word.
using Release78c6c0Fn = void(void* handle);
// The callback held at +0x100: cdecl, two words (status, context).
using Callback78c6c0Fn = void(int status, void* context);

}  // namespace

// 0x0078C6C0, 101 bytes. Completes a request: the callback at +0x100 is
// called with the status and the context at +0x104 and dropped unless the
// status is 2; a first argument of 1 with status 0 and a handle at +0xF8
// clears +0xFC and releases the handle (0x00837090). 0x0091CA90 is set
// to 1 on every path. Thiscall, `ret 0x8`.
void NFS_THISCALL Complete_78c6c0(void* self, int kind, int status) {
    Callback78c6c0Fn* const callback = At<Callback78c6c0Fn*>(self, 0x100);
    if (callback != nullptr) {
        callback(status, At<void*>(self, 0x104));
        if (status != 2) {
            At<unsigned>(self, 0x100) = 0u;
        }
    }
    if (kind == 1 && status == 0) {
        void* const handle = At<void*>(self, 0xf8);
        if (handle != nullptr) {
            At<int>(self, 0xfc) = 0;
            ::nfs::Named<Release78c6c0Fn>(&::nfs::net::DropCallback_837090)(handle);
        }
    }
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
// 0x004AE8F0 EAXSound::PlayUISoundFX: thiscall, `ret 0x4`.
using Sound78c7c0Fn = void NFS_THISCALL(void* sound, int effect);
// 0x0083A670: cdecl; its body reads two words (`[esp+0xc]`, `[esp+0x10]`
// under two pushes).
// 0x0083B210: cdecl, four words.
// 0x00837690: cdecl, two words -- a record lookup.
using Lookup78c7c0Fn = void*(void* holder, const void* key);
// 0x008371A0: cdecl, one word.
using Ask78c7c0Fn = int(void* record);
// 0x00572E80: cdecl, two words (a kind and a byte).

// Whether the profile at 0x0091CF90 has reached level 2 at +0x19C.
bool Online_78c7c0() {
    return At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) >= 2;
}

}  // namespace

// 0x0078C7C0, 261 bytes. Handles an incoming message by its four-char tag
// at +0x00: 'chat' plays UI sound 0x56 (0x004AE8F0 on 0x00911FA8) and
// marks it (kind 0), 'invt' marks it as kind 3, anything else is kind 0
// unmarked. The sender field "0x008B68C4" is pulled from the text at +0x14
// into a zeroed 32-byte buffer (0x0083A670, 0x0083B210 with the fallback
// at 0x008B68CC). Online (+0xF8 handle, profile level >= 2) a known sender
// (0x00837690) that answers 0x008371A0 is released (0x008375E0) and the
// body ends there; otherwise 0x00572E80 gets the kind and mark and
// 0x0091CA90 is set to 1. Thiscall, `ret 0x4`.
void NFS_THISCALL Receive_78c7c0(void* self, void* message) {
    const unsigned tag = At<unsigned>(message, 0x0);
    unsigned kind = 0u;
    unsigned char marked = 0u;
    if (tag == 0x63686174u) {
        marked = 1u;
        ::nfs::CodeAt<Sound78c7c0Fn>(0x004ae8f0u)(
            NFS_OBJ(bss_00911FA8, .field_00), 0x56);
    } else if (tag == 0x696e7674u) {
        kind = 3u;
        marked = 1u;
    }
    alignas(4) char sender[0x20];
    ::nfs::FillWords(sender, 0u, 8u);
    void* const pulled = static_cast<void*>(const_cast<char*>(::nfs::net::ParameterLookup::Find(
        reinterpret_cast<const char*>(At<void*>(message, 0x14)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B68C4)))));
    ::nfs::net::ParameterValueReader::Read(
        static_cast<const char*>(pulled),
        sender,
        0x20,
        reinterpret_cast<const char*>(NFS_AT(unknownChatSenderText)));
    void* const handle = At<void*>(self, 0xf8);
    if (handle != nullptr && Online_78c7c0()) {
        void* const record =
            ::nfs::Named<::nfs::net::Lookup_837690Fn>(&::nfs::net::Lookup_837690)(handle, sender);
        if (record != nullptr &&
            ::nfs::CodeAt<Ask78c7c0Fn>(0x008371a0u)(record) != 0) {
            ::nfs::net::DocumentPendingEntries::Purge(
                static_cast<::nfs::net::DocumentPendingEntries*>(record), 0);
            return;
        }
    }
    ::nfs::frontend::session_status::SetBit(kind, marked);
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0078D330, 53 bytes. Reads the record of the parser at +0x4 into a
// 0x924-byte local (0x008438F0, cdecl, two words; it writes up to +0x923),
// hands it to slot +0xC (thiscall, one word: the esp balance after the
// call proves the slot pops it) and sets the byte +0xF0. thiscall, ret.
using Read78d330Fn = void(void* parser, void* out);
using Deliver78d330Fn = void NFS_THISCALL(void* self, void* record);

void NFS_THISCALL Refresh_78d330(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    unsigned char record[0x924];
    ::nfs::Named<Read78d330Fn>(&::nfs::net::ParseForm_8438f0)(At<void*>(self, 0x4), record);
    Slot<Deliver78d330Fn>(self, 0xc)(self, record);
    obj->field_f0 = 1u;
}

}  // namespace nfs::net

namespace nfs::net {
// 0x0078D3C0, 54 bytes. Reads the news record of the parser at +0x4 into
// a 0x11C-byte local (0x00843FA0, cdecl, two words; it writes up to
// +0x117), hands its answer and the record to slot +0x14 (thiscall, two
// words: the original's esp balance after the call proves the slot pops
// them), and sets the byte +0xF0. thiscall, ret.
using Read78d3c0Fn = void*(void* parser, void* out);
using Deliver78d3c0Fn = void NFS_THISCALL(void* self, void* text,
                                          void* record);

void NFS_THISCALL Refresh_78d3c0(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    unsigned char record[0x11c];
    void* const text =
        ::nfs::Named<::nfs::sweep49::ReadNews_843fa0Fn>(&::nfs::sweep49::ReadNews_843fa0)(At<void*>(self, 0x4), record);
    Slot<Deliver78d3c0Fn>(self, 0x14)(self, text, record);
    obj->field_f0 = 1u;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// 0x0051A2F0 answers in eax; the named seats drop it.
using Plain51a2f0Fn = void* NFS_THISCALL(void* self);

}  // namespace

// The base offer table supplies these defaults; the screen overrides some slots.
template <unsigned Slot>
__attribute__((naked, noipa)) unsigned NFS_THISCALL OfferDefaultWord(const CWebOfferUG2*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL DefaultOfferPromoResult(const CWebOfferUG2*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL DefaultOfferCreditResult(const CWebOfferUG2*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) int NFS_THISCALL DefaultOfferNewsStatus(const CWebOfferUG2*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

// Slot +0x28 of the object's own table: thiscall, no words -- a status.
using Status791780Fn = int NFS_THISCALL(void* self);
// 0x00842CF0: cdecl, two words.
using Close791780Fn = void(void* channel, int status);

// 0x00791780, 117 bytes. The reply to the message at +0x08, by its tag:
// 'card' 0x0078D4F0, 'altr' 0x0078D400, 'http' 0x0078D5A0, 'prom'
// 0x0078D430 (tail jumps). 'news': slot +0x28 answers a status; below 10
// (signed, `jge` at 0x007917D5) the channel at +0x04 is closed with it
// (0x00842CF0), +0xF0 cleared and slot +0x3C tail-called. Thiscall, bare
// `ret`.
void NFS_THISCALL Reply_791780(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    switch (*obj->field_8) {
    case 0x63617264u:
        ::nfs::Named<Plain7906b0Fn>(&::nfs::net::Load_78d4f0)(self);
        return;
    case 0x616c7274u:
        ::nfs::CodeAt<Plain7906b0Fn>(0x0078d400u)(self);
        return;
    case 0x68747470u:
        ::nfs::Named<Plain7906b0Fn>(&::nfs::audio::Turn_78d5a0)(self);
        return;
    case 0x70726f6du:
        ::nfs::Named<Plain7906b0Fn>(&::nfs::net::Save_78d430)(self);
        return;
    case 0x6e657773u: {
        const int status = Slot<Status791780Fn>(self, 0x28)(self);
        if (status >= 10) {
            return;
        }
        ::nfs::Named<Close791780Fn>(&::nfs::audio::RewriteActionLine_842cf0)(At<void*>(self, 0x04),
                                                  status);
        obj->field_f0 = 0u;
        Slot<Plain7906b0Fn>(self, 0x3c)(self);
        return;
    }
    default:
        return;
    }
}

}  // namespace nfs::net

namespace nfs::net {
// 0x007924A0, 35 bytes. Resets a record: -1 at +0 and +4, halfword 0 at
// +8, 0 at +0x10 and +0x14, -1.0f (0xBF800000) at +0x18. Answers self
// (mov eax,ecx). thiscall, `ret`.
void* NFS_THISCALL Reset_7924a0(void* self) {
    At<unsigned>(self, 0x4) = 0xffffffffu;
    At<unsigned>(self, 0x0) = 0xffffffffu;
    At<unsigned short>(self, 0x8) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<float>(self, 0x18) = -1.0f;
    return self;
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00792920, 106 bytes. Constructor: an empty ring at +0x00 (both words
// pointing at the object), the member at +0x08 (0x0051A2F0), +0x234..
// +0x23C set to -1, +0x22C cleared as a byte and +0x230 as a word. The EH
// frame only covers the member construction. Answers the object.
// Thiscall, bare `ret`.
void* NFS_THISCALL Construct_792920(void* self) {
    auto* const obj = static_cast<PersonaRecordCache::Storage*>(self);
    obj->links_00.next = self;
    obj->links_00.previous = self;
    ::nfs::Named<::nfs::net::Construct_51a2f0Fn>(&::nfs::net::Construct_51a2f0)(
        static_cast<char*>(self) + 0x08);
    obj->field_234 = -1;
    obj->field_238 = 0xffffffffu;
    obj->field_23c = 0xffffffffu;
    obj->field_22c = 0u;
    obj->field_230 = nullptr;
    return self;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
// 0x00792F80, 126 bytes. Constructor: six eight-byte elements at +0x00
// (0x0078B650, destroyed by 0x007925E0), an empty ring at +0x30, +0x38..
// +0x48 zeroed, bytes +0x4C, +0x4D, +0x4E, +0x70, +0x71 cleared, then the
// mutex at 0x009B441C created (0x007EC1A7). The EH frame covers only the
// member construction. Answers the object. Thiscall, bare `ret`.
__attribute__((noipa, force_align_arg_pointer))
LobbyCore* InitializeLobby(LobbyCore* core) {
    ::nfs::array::ConstructElements(
        core, 8u, 6,
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x0078b650u),
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(
            &::nfs::containers::RingLinks::ClearRuntimeStorage<0x007925e0u>));
    void* const ring = &core->links_30;
    core->links_30.next = ring;
    core->links_30.previous = ring;
    core->field_38 = nullptr;
    core->field_3c = nullptr;
    core->field_40 = nullptr;
    core->loginCancel = nullptr;
    core->loginCancelContext = nullptr;
    core->field_4c = 0u;
    core->field_4d = 0u;
    core->field_4e = 0u;
    core->field_70 = 0u;
    core->field_71 = 0u;
    ::nfs::thread::SystemMutex::Initialize(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    return core;
}

}  // namespace

LobbyCore* NFS_THISCALL LobbyCore::Construct(LobbyCore* core) {
    return InitializeLobby(core);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078c6c0, nfs::net::Complete_78c6c0);
NFS_DIAGNOSTIC_CODE(0x0078c6c0, nfs::net::Complete_78c6c0);
NFS_BIND_CODE(0x0078c7c0, nfs::net::Receive_78c7c0);
NFS_DIAGNOSTIC_CODE(0x0078c7c0, nfs::net::Receive_78c7c0);
NFS_BIND_CODE(0x0078d330, nfs::net::Refresh_78d330);
NFS_DIAGNOSTIC_CODE(0x0078d330, nfs::net::Refresh_78d330);
NFS_BIND_CODE(0x0078d3c0, nfs::net::Refresh_78d3c0);
NFS_DIAGNOSTIC_CODE(0x0078d3c0, nfs::net::Refresh_78d3c0);
NFS_BIND_CODE(0x00791780, nfs::net::Reply_791780);
NFS_DIAGNOSTIC_CODE(0x00791780, nfs::net::Reply_791780);
NFS_BIND_CODE(0x007924a0, nfs::net::Reset_7924a0);
NFS_DIAGNOSTIC_CODE(0x007924a0, nfs::net::Reset_7924a0);
NFS_BIND_CODE(0x00792920, nfs::net::Construct_792920);
NFS_DIAGNOSTIC_CODE(0x00792920, nfs::net::Construct_792920);
NFS_BIND_CODE(0x00792f80, nfs::net::LobbyCore::Construct);
NFS_DIAGNOSTIC_CODE(0x00792f80, nfs::net::LobbyCore::Construct);

namespace nfs::net {

namespace {
void NFS_THISCALL InitializePeerRecord(void* storage) {
    Reset_7924a0(storage);
}

void NFS_THISCALL DestroyPeerRecord(void*) {}

void DestroyPeerRecords() {
    ::nfs::array::DestroyElements(
        reinterpret_cast<void*>(::nfs::net::SessionPeerTableAddress()),
        ::nfs::net::kSessionPeerStride, ::nfs::net::kSessionPeerCount,
        DestroyPeerRecord);
}
}  // namespace

// Native startup slot 0x0088DA70 constructs the array before registering cleanup.
int InitializePeerRecords() {
    ::nfs::array::ConstructElements(
        reinterpret_cast<void*>(::nfs::net::SessionPeerTableAddress()),
        ::nfs::net::kSessionPeerStride, ::nfs::net::kSessionPeerCount,
        InitializePeerRecord, DestroyPeerRecord);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyPeerRecords);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0088da70, nfs::net::InitializePeerRecords);
NFS_DIAGNOSTIC_CODE(0x0088da70, nfs::net::InitializePeerRecords);

NFS_BIND_CODE(0x0078d140, nfs::net::OfferDefaultWord<6>);
NFS_DIAGNOSTIC_CODE(0x0078d140, nfs::net::OfferDefaultWord<6>);

NFS_BIND_CODE(0x005122c0, nfs::net::DefaultOfferPromoResult);
NFS_DIAGNOSTIC_CODE(0x005122c0, nfs::net::DefaultOfferPromoResult);

NFS_BIND_CODE(0x005122d0, nfs::net::DefaultOfferCreditResult);
NFS_DIAGNOSTIC_CODE(0x005122d0, nfs::net::DefaultOfferCreditResult);

NFS_BIND_CODE(0x0078d150, nfs::net::OfferDefaultWord<9>);
NFS_DIAGNOSTIC_CODE(0x0078d150, nfs::net::OfferDefaultWord<9>);

NFS_BIND_CODE(0x0078d160, nfs::net::DefaultOfferNewsStatus);
NFS_DIAGNOSTIC_CODE(0x0078d160, nfs::net::DefaultOfferNewsStatus);
