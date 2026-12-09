#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/original_data/presence_text_records.h"
#include "core/original_data/shared/shared_text_separators.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/documents/web_offer_dispatch.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "platform/imports.h"
#include "game/net/containers/filtered_list.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/session_status.h"
#include "game/net/transport/callback_registry.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void DropCallback_837090(void* stream);
}  // namespace nfs::net



// The online-lobby block of the image, 0x0078C490 through 0x0078E8B0.
//
// One subsystem seen from several sides: a table of six fixed-width name
// slots (0x161 bytes apiece, starting at this+0x110, the name inside each at
// +0xC1), the message boxes the lobby raises through the localisation table
// and the dialogue publisher at 0x00598970, a handful of accessors that reach
// a handle kept at this+0xF8, and the refcounted singleton at 0x009B4438 that
// four of these guard with the lock at 0x009B441C. They sit together in the
// image and share their shapes, so each shape is written once here and named
// at every address that wears it.
//
// Everything we have already restored is called BY NAME, never through
// OriginalAt: the first five bytes of those hold our own jump now, and an
// OriginalAt on one of them would come straight back into this module. The
// declarations below are copies of their definitions', so a signature that
// drifts is a compile error instead of a wrong call in a lobby.


namespace nfs::str {
int ToLong(const char* text);
int Compare(const char* left, const char* right);
char* CopyN(char* dst, const char* src, unsigned count);
int Format(char* destination, const char* format, ...);
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

unsigned char* Ptr(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The slots the original walks with `rep stosd` sit 0x161 bytes apart, so
// every one after the first lands off a four-byte boundary, and the record
// the caller hands in at 0x0078CF80 is no better aligned. A packed one-word
// struct is how a store that promises nothing about alignment is spelled; a
// plain `unsigned*` would let the compiler assume an alignment the original
// never had.
struct Word {
    unsigned value;
} __attribute__((packed));

// The empty string every one of these hands to the value copier and to the
// dialogue publisher, at its own address in the image rather than as a
// literal of ours, so make consts sees the same word on both sides.
constexpr auto kEmptyText = NFS_COPY_LOCATION(sharedZeroSentinel);

// The two Win32 refcount imports the game reaches through its own IAT slots --
// InterlockedIncrement at 0x0089009C and InterlockedDecrement at 0x008900A0 --
// on the object at 0x009B4438. Going through the slots is how the original
// reaches them, so no windows.h enters src/game.
using CounterFn = long NFS_STDCALL(long*);

void CountThroughSlot(unsigned slot) {
    (*Global<CounterFn*>(slot))(reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
}

// The lock at 0x009B441C, taken by the four accessors at the end of the file
// around a refcount up and down on the shared object.
void* SharedLock() { return reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)); }

// The publisher at 0x00598970: seven words on the stack, cdecl, plain ret.
// Whatever it leaves in eax the message-box shapes below leave there too.
using PublishFn = int(const char*, const char*, int, unsigned, unsigned,
                      unsigned, const char*);

// The six-slot table: 0x161 bytes each from this+0x110, with the name of the
// slot at +0xC1 inside it -- that is this+0x1D1 for the first.
const unsigned kSlotBase = 0x110u;
const unsigned kSlotStride = 0x161u;
const unsigned kSlotName = 0xc1u;
const int kSlotCount = 6;

}  // namespace

// ------------------------------------------------------- the entry list ----

// 0x0078C490. Count the entries of the list behind this+0x00 whose first word
// is three, into the counter at this+0x0C. The counter is cleared before the
// call at 0x0083FF00, not after it. The list's own count is re-read from its
// head on every turn of the loop -- the original loads it into edi inside the
// loop, not once before it -- and the entries start 0x90 into the list and
// stand 0xB0 apart. 0x0085CE00 is ours and adds 0x190; the null test on its
// answer is the original's and stays.
void NFS_THISCALL CountThrees_78c490(void* self) {
    At<unsigned>(self, 0xc) = 0;
    ::nfs::net::CallbackRegistry::Poll();

    void* const list = ReportingSessionRoster::LocateTable(At<void*>(self, 0x0));
    if (list == nullptr) {
        return;
    }
    if (At<int>(list, 0x0) <= 0) {
        return;
    }

    unsigned char* entry = Ptr(list, 0x90);
    int index = 0;
    int count;
    do {
        if (*reinterpret_cast<const int*>(entry) == 3) {
            ++At<unsigned>(self, 0xc);
        }
        count = At<int>(list, 0x0);
        ++index;
        entry += 0xb0;
    } while (index < count);
}

// 0x0078C4E0. Whether the list behind this+0x00 exists and holds anything.
// The answer comes back in al only.
bool NFS_THISCALL HasEntries_78c4e0(void* self) {
    const unsigned head = At<unsigned>(self, 0x0);
    if (head == 0) {
        return false;
    }
    void* const list = ReportingSessionRoster::LocateTable(reinterpret_cast<const void*>(head));
    return At<int>(list, 0x0) > 0;
}

// 0x0078C580. Clear the counter at this+0x0C, but only when the list behind
// this+0x00 exists and is not empty, and hand the raw head -- not the offset
// one -- to 0x0085CD80 first. The original reloads this+0x00 for that call.
void NFS_THISCALL DrainIfFilled_78c580(void* self) {
    const unsigned head = At<unsigned>(self, 0x0);
    if (head == 0) {
        return;
    }
    void* const list = ReportingSessionRoster::LocateTable(reinterpret_cast<const void*>(head));
    if (list == nullptr) {
        return;
    }
    if (At<int>(list, 0x0) == 0) {
        return;
    }
    ReportingSessions::ClearPeers(reinterpret_cast<void*>(At<unsigned>(self, 0x0)));
    At<unsigned>(self, 0xc) = 0;
}

// 0x0078C5C0 is not replaced here but in constructstridedrecord.cpp.
// src/game/frontend/legacy/nodewalk.cpp reaches it through CodeAt, from the
// constructor guard of the singleton at 0x009B4C08.

// ------------------------------------------------------- the handle at F8 ----

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078C640. Release the handle at this+0xF8 under the lock at 0x009B46EC.
// The handle is read once for the test and once more for the call; the lock is
// released by a tail jump in the original, so it is held across the call.
void NFS_THISCALL ReleaseLocked_78c640(void* self) {
    if (At<void*>(self, 0xf8) == nullptr) {
        return;
    }
    void* const lock = reinterpret_cast<void*>(NFS_ADDR(NFS_OBJ(bss_009B46EC, .unk_00)));
    ::nfs::thread::SystemMutex::Lock(lock);
    ::nfs::net::RequestCompletionSession::FinishPending(
        static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, 0xf8)));
    ::nfs::thread::SystemMutex::Unlock(lock);
}

// 0x0078C680. Clear the word at this+0xFC and hand the handle at this+0xF8 to
// 0x00837090. Both happen on the non-null path only; the handle itself is not
// cleared.
void NFS_THISCALL Stop_78c680(void* self) {
    void* const handle = At<void*>(self, 0xf8);
    if (handle == nullptr) {
        return;
    }
    At<unsigned>(self, 0xfc) = 0;
    ::nfs::Named<void(void*)>(&::nfs::net::DropCallback_837090)(handle);
}

// 0x0078CE70. Count flagged peers if the lobby has a session.
int NFS_THISCALL CountLobbyPeers(void* self) {
    auto* const session = At<RequestCompletionSession*>(self, 0xf8);
    return session != nullptr ? RequestCompletionSession::CountFlaggedPeers(session) : 0;
}

// 0x0078D070. Four words from the caller and the handle at this+0xF8 in front
// of them, into 0x00837D10. The original loads all four before it pushes any,
// which changes nothing here.
int NFS_THISCALL Send_78d070(void* self, void* first, void* second,
                             void* third, void* fourth) {
    return RequestCompletionSession::RemoveNamedRecord(
        static_cast<RequestCompletionSession*>(At<void*>(self, 0xf8)),
        static_cast<const char*>(first), reinterpret_cast<unsigned>(second), third, fourth);
}

// ------------------------------------------------------ the six-slot table ----

// 0x0078C8E0. The index of the first slot whose first byte is zero, or -1 when
// all six are taken. The loop tests the byte, not the whole word.
int NFS_THISCALL FirstFreeSlot_78c8e0(void* self) {
    const unsigned char* slot = Ptr(self, kSlotBase);
    for (int index = 0; index < kSlotCount; ++index) {
        if (*slot == 0) {
            return index;
        }
        slot += kSlotStride;
    }
    return -1;
}

// 0x0078C900. Whether the name belongs to any of the six slots. The original
// walks all six even after it has matched -- it sets a flag and carries on --
// so a comparison that would crash on the seventh would crash here too.
bool NFS_THISCALL SlotNameTaken_78c900(void* self, const char* name) {
    bool found = false;
    const char* slot = reinterpret_cast<const char*>(
        Ptr(self, kSlotBase + kSlotName));
    for (int index = 0; index < kSlotCount; ++index) {
        if (nfs::str::Compare(name, slot) == 0) {
            found = true;
        }
        slot += kSlotStride;
    }
    return found;
}

// 0x0078C940. The slot that carries the name, by its base and not by its name
// field, or null. This one does stop at the first match.
void* NFS_THISCALL FindSlotByName_78c940(void* self, const char* name) {
    const char* slot = reinterpret_cast<const char*>(
        Ptr(self, kSlotBase + kSlotName));
    for (int index = 0; index < kSlotCount; ++index) {
        if (nfs::str::Compare(name, slot) == 0) {
            return Ptr(self, kSlotBase + kSlotStride * static_cast<unsigned>(
                                             index));
        }
        slot += kSlotStride;
    }
    return nullptr;
}

// 0x0078C990. Zero every slot that carries the name -- all 0x161 bytes of it,
// which the original spells as 0x58 words and one byte of `rep stos`. It does
// not stop at the first match either.
//
// The fill is written out word by word on purpose: at -O3 any loop shaped like
// a fill goes to memset, and the original makes no call there.
void NFS_THISCALL ClearSlotByName_78c990(void* self, const char* name) {
    unsigned char* slot = Ptr(self, kSlotBase);
    for (int index = 0; index < kSlotCount; ++index) {
        if (nfs::str::Compare(
                name, reinterpret_cast<const char*>(slot + kSlotName)) == 0) {
            Word* const w = reinterpret_cast<Word*>(slot);
            w[0x00].value = w[0x01].value = w[0x02].value = w[0x03].value = 0;
            w[0x04].value = w[0x05].value = w[0x06].value = w[0x07].value = 0;
            w[0x08].value = w[0x09].value = w[0x0a].value = w[0x0b].value = 0;
            w[0x0c].value = w[0x0d].value = w[0x0e].value = w[0x0f].value = 0;
            w[0x10].value = w[0x11].value = w[0x12].value = w[0x13].value = 0;
            w[0x14].value = w[0x15].value = w[0x16].value = w[0x17].value = 0;
            w[0x18].value = w[0x19].value = w[0x1a].value = w[0x1b].value = 0;
            w[0x1c].value = w[0x1d].value = w[0x1e].value = w[0x1f].value = 0;
            w[0x20].value = w[0x21].value = w[0x22].value = w[0x23].value = 0;
            w[0x24].value = w[0x25].value = w[0x26].value = w[0x27].value = 0;
            w[0x28].value = w[0x29].value = w[0x2a].value = w[0x2b].value = 0;
            w[0x2c].value = w[0x2d].value = w[0x2e].value = w[0x2f].value = 0;
            w[0x30].value = w[0x31].value = w[0x32].value = w[0x33].value = 0;
            w[0x34].value = w[0x35].value = w[0x36].value = w[0x37].value = 0;
            w[0x38].value = w[0x39].value = w[0x3a].value = w[0x3b].value = 0;
            w[0x3c].value = w[0x3d].value = w[0x3e].value = w[0x3f].value = 0;
            w[0x40].value = w[0x41].value = w[0x42].value = w[0x43].value = 0;
            w[0x44].value = w[0x45].value = w[0x46].value = w[0x47].value = 0;
            w[0x48].value = w[0x49].value = w[0x4a].value = w[0x4b].value = 0;
            w[0x4c].value = w[0x4d].value = w[0x4e].value = w[0x4f].value = 0;
            w[0x50].value = w[0x51].value = w[0x52].value = w[0x53].value = 0;
            w[0x54].value = w[0x55].value = w[0x56].value = w[0x57].value = 0;
            slot[0x160] = 0;
        }
        slot += kSlotStride;
    }
}

// ---------------------------------------------------------- message boxes ----

// The lobby's message boxes, one shape six times over. A key goes to the
// localisation table at 0x0056BC10, the string that comes back is the format
// for a 0x80-byte line on the stack, and the line goes to the publisher at
// 0x00598970 behind a screen name, an empty string, a four and three hashes.
//
// The 0x80 bytes are not a string the caller can see: they live and die inside
// the call. Only the key, the screen name and the middle hash change from one
// address to the next, so those three are the template parameters.
namespace {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

template <unsigned Key, auto Screen, unsigned Hash>
int Publish(char* line, void* argument) {
    nfs::str::FormatIgnoringSize(line, 0x80,
                                 Text(::nfs::frontend::FindOrFallback(
                                     Key)),
                                 argument);
    return ::nfs::CodeAt<PublishFn>(0x00598970u)(Text(Screen.Address()), Text(kEmptyText.Address()), 4,
                                              0x417b2601u, Hash, Hash, line);
}

}  // namespace

// 0x0078CC70, 0x0078CCD0, 0x0078CD80. The flat frame: the line is left as the
// formatter finds it.
template <unsigned Key, auto Screen, unsigned Hash>
int NFS_STDCALL ShowLine(void* argument) {
    char line[0x80];
    return Publish<Key, Screen, Hash>(line, argument);
}

// 0x0078CB70, 0x0078CBF0. The same with the line zeroed first -- the original
// aligns its frame and clears all 0x80 bytes before the formatter runs. The
// clear is written out word by word for the same reason as the slot fill.
template <unsigned Key, auto Screen, unsigned Hash>
int NFS_STDCALL ShowClearedLine(void* argument) {
    unsigned words[0x20];
    words[0x00] = words[0x01] = words[0x02] = words[0x03] = 0;
    words[0x04] = words[0x05] = words[0x06] = words[0x07] = 0;
    words[0x08] = words[0x09] = words[0x0a] = words[0x0b] = 0;
    words[0x0c] = words[0x0d] = words[0x0e] = words[0x0f] = 0;
    words[0x10] = words[0x11] = words[0x12] = words[0x13] = 0;
    words[0x14] = words[0x15] = words[0x16] = words[0x17] = 0;
    words[0x18] = words[0x19] = words[0x1a] = words[0x1b] = 0;
    words[0x1c] = words[0x1d] = words[0x1e] = words[0x1f] = 0;
    return Publish<Key, Screen, Hash>(reinterpret_cast<char*>(words), argument);
}

// 0x0078CD30. The odd one of the family: it takes an argument and never reads
// it. The original pushes its key for the table lookup and then does NOT pop
// it -- the slot stays where it is and becomes the formatter's one variadic
// word, so the key formats itself. Its screen is the empty string and its hash
// is a different one.
int NFS_STDCALL ShowKeyLine_78cd30(void* /*ignored*/) {
    char line[0x80];
    return Publish<0x88a7cf05u, kEmptyText, 0x1cad26e2u>(
        line, reinterpret_cast<void*>(0x88a7cf05u));
}

// 0x0078C6A0. A counter printed into sixteen bytes of stack that nothing ever
// reads: the frame goes away with the call. It takes one word and never reads
// that either. What the formatter returns is what this returns.
int NFS_STDCALL PrintCounter_78c6a0(void* /*ignored*/) {
    const int counter = Global<int>(NFS_AT(bss_00925968));
    char line[0x10];
    return nfs::str::Format(line, Text(NFS_AT(rdata_008B68BC)), counter);
}

// ------------------------------------------------------------ the record ----

// 0x0078CF80. Read six named values out of the text at the caller's object
// plus 0x7C and lay them out in the 0x70-byte record the caller hands in: four
// integers at +0x20, +0x24, +0x48 and +0x6C and two 0x20-byte strings at +0x28
// and +0x4C. The record comes back in eax.
//
// The original builds the whole thing on its own stack and copies it out with
// `rep movsd` of 0x1C words at the end. Parts of the record it never writes --
// the leading 0x20 bytes, and whatever a short string leaves unused inside its
// 0x20 -- therefore carry whatever its frame held. Those are zeroed here
// instead of left indeterminate: reading an uninitialised local is something
// the compiler is allowed to act on, and nothing can be reading stack litter
// through a field the original fills with its own leftovers. The clear and the
// copy are both written out word by word, because at -O3 a loop shaped like
// either goes to memset or memcpy and the original makes no call there.
void* NFS_THISCALL ReadRecord_78cf80(void* /*self*/, void* record, void* owner) {
    const char* const text = reinterpret_cast<const char*>(Ptr(owner, 0x7c));

    unsigned words[0x1c];
    words[0x00] = words[0x01] = words[0x02] = words[0x03] = 0;
    words[0x04] = words[0x05] = words[0x06] = words[0x07] = 0;
    words[0x08] = words[0x09] = words[0x0a] = words[0x0b] = 0;
    words[0x0c] = words[0x0d] = words[0x0e] = words[0x0f] = 0;
    words[0x10] = words[0x11] = words[0x12] = words[0x13] = 0;
    words[0x14] = words[0x15] = words[0x16] = words[0x17] = 0;
    words[0x18] = words[0x19] = words[0x1a] = words[0x1b] = 0;

    char* const line = reinterpret_cast<char*>(words);

    At<int>(line, 0x20) = nfs::str::ParseInt(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(onlineEventKey))), 0);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presenceSKey))),
        line + 0x28, 0x20, Text(kEmptyText.Address()));
    At<int>(line, 0x48) = nfs::str::ParseInt(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presencePKey))), 0);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presenceWKey))),
        line + 0x4c, 0x20, Text(kEmptyText.Address()));
    At<int>(line, 0x6c) = nfs::str::ParseInt(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presenceVersionKey))), 0);
    At<int>(line, 0x24) = nfs::str::ParseInt(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(singleLetterR))), 0);

    Word* const out = reinterpret_cast<Word*>(record);
    out[0x00].value = words[0x00];
    out[0x01].value = words[0x01];
    out[0x02].value = words[0x02];
    out[0x03].value = words[0x03];
    out[0x04].value = words[0x04];
    out[0x05].value = words[0x05];
    out[0x06].value = words[0x06];
    out[0x07].value = words[0x07];
    out[0x08].value = words[0x08];
    out[0x09].value = words[0x09];
    out[0x0a].value = words[0x0a];
    out[0x0b].value = words[0x0b];
    out[0x0c].value = words[0x0c];
    out[0x0d].value = words[0x0d];
    out[0x0e].value = words[0x0e];
    out[0x0f].value = words[0x0f];
    out[0x10].value = words[0x10];
    out[0x11].value = words[0x11];
    out[0x12].value = words[0x12];
    out[0x13].value = words[0x13];
    out[0x14].value = words[0x14];
    out[0x15].value = words[0x15];
    out[0x16].value = words[0x16];
    out[0x17].value = words[0x17];
    out[0x18].value = words[0x18];
    out[0x19].value = words[0x19];
    out[0x1a].value = words[0x1a];
    out[0x1b].value = words[0x1b];
    return record;
}

// 0x0078CEA0 is not replaced here but in statsline.cpp.
// src/game/net/legacy/telemetry.cpp reaches it through CodeAt, from the
// snapshot-and-report family.

namespace {

// The first 0x70 bytes of the reporting object, which 0x0078CEA0 takes by
// value: the original copies them onto the stack with `rep movsd` of 0x1C
// words and then calls, and a by-value struct argument is the same stack
// layout and the same 0x74 the callee drops on the way out. The same shape
// src/game/net/legacy/telemetry.cpp uses for its own callers of that address.
struct Snapshot {
    unsigned words[28];
};

using ReportFn = void NFS_THISCALL(void*, Snapshot, unsigned);

}  // namespace

// 0x0078D0C0. Hand the sink behind 0x0078C730 a copy of this object plus the
// word at +0x70. The singleton is fetched after the copy in the original and
// before it here; it does not touch the object, so the order does not show.
void NFS_THISCALL Report_78d0c0(void* self) {
    const unsigned tag = At<unsigned>(self, 0x70);
    void* const sink = nfs::frontend::SingletonAt9b4c08();
    ::nfs::CodeAt<ReportFn>(0x0078cea0u)(
        sink, *reinterpret_cast<const Snapshot*>(self), tag);
}

// --------------------------------------------------------- the connection ----

// 0x0078D1B0. Open whatever 0x00844120 opens, keep it at this+0x04 and say
// whether it came back. The slot is written on both paths.
bool NFS_THISCALL CWebOffer_Initialise(void* self, void* argument) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    void* const opened = ::nfs::CodeAt<void*(void*)>(0x00844120u)(argument);
    obj->field_4 = opened;
    return opened != nullptr;
}

// 0x0078D1D0 is not replaced here but in frontend/webofferholder.cpp.

// 0x0078D1F0. Copy the seven strings of the caller's descriptor into this
// object at the widths the original uses -- 0x13, 0x1F, 0x1F, 0x03, 0x03, 0x1F
// and 0x27 -- clear the byte at +0x20 and the one at +0xF0, and hand the
// connection at this+0x04 its name and the descriptor's last word. Nothing
// happens and false comes back when there is no connection.
//
// Str_CopyN does not pad and does not terminate a truncated result, which is
// why the widths matter and why the byte at +0x20 -- the terminator of the
// first field -- is cleared by hand.
bool NFS_THISCALL CWebOffer_Start(void* self, void* descriptor) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    void* const connection = obj->field_4;
    if (connection == nullptr) {
        return false;
    }

    char* const name = reinterpret_cast<char*>(Ptr(self, 0xc));
    nfs::str::CopyN(name, At<const char*>(descriptor, 0x00), 0x13);
    nfs::str::CopyN(reinterpret_cast<char*>(Ptr(self, 0x40)),
                    At<const char*>(descriptor, 0x04), 0x1f);
    nfs::str::CopyN(reinterpret_cast<char*>(Ptr(self, 0x60)),
                    At<const char*>(descriptor, 0x08), 0x1f);
    nfs::str::CopyN(reinterpret_cast<char*>(Ptr(self, 0x80)),
                    At<const char*>(descriptor, 0x0c), 0x3);
    nfs::str::CopyN(reinterpret_cast<char*>(Ptr(self, 0x84)),
                    At<const char*>(descriptor, 0x10), 0x3);
    nfs::str::CopyN(reinterpret_cast<char*>(Ptr(self, 0x88)),
                    At<const char*>(descriptor, 0x14), 0x1f);
    nfs::str::CopyN(reinterpret_cast<char*>(Ptr(self, 0xa8)),
                    At<const char*>(descriptor, 0x18), 0x27);

    At<unsigned char>(self, 0x20) = 0;
    ::nfs::CodeAt<void(void*, void*)>(0x00842940u)(obj->field_4, name);
    ::nfs::CodeAt<void(void*, void*)>(0x00842a20u)(
        obj->field_4, At<void*>(descriptor, 0x1c));
    obj->field_f0 = 0;
    return true;
}

// ------------------------------------------------------------ odds and ends ----

// 0x0078CE40. Reset all four of whatever 0x00572E80 resets, index by index,
// with a zero second word each time.
void BuddyCore_clearEAMStatusIcons() {
    ::nfs::frontend::session_status::SetBit(0, 0);
    ::nfs::frontend::session_status::SetBit(1, 0);
    ::nfs::frontend::session_status::SetBit(2, 0);
    ::nfs::frontend::session_status::SetBit(3, 0);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078D650. A name that begins with "0x" is a hexadecimal hash: parse it,
// say so through the flag, and put it through the fallback table. Anything
// else -- a null name included -- clears the flag and comes back as the
// pointer it was handed, which is what the original leaves in eax on that
// path. The flag pointer may be null on both paths.
unsigned NFS_STDCALL ResolveName_78d650(const char* name, unsigned char* flag) {
    if (name == nullptr || name[0] != '0' || name[1] != 'x') {
        if (flag != nullptr) {
            *flag = 0;
        }
        return reinterpret_cast<unsigned>(name);
    }
    const int parsed = nfs::str::ToLong(name);
    if (flag != nullptr) {
        *flag = 1;
    }
    return ::nfs::frontend::FindOrFallback(static_cast<unsigned>(parsed));
}

// 0x0078D6A0. One word with a fixed set of bits forced on.
unsigned Tag_78d6a0(unsigned value) { return value | 0x0eb0ffe0u; }

// 0x0078D6B0. Run the base constructor at 0x00586290 on this object and the
// caller's word, then put this class's vtable at 0x008B693C in and clear the
// byte at +0x44. The object comes back in eax.
void* NFS_THISCALL Construct_78d6b0(void* self, void* argument) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x00586290u)(self, argument);
    At<unsigned>(self, 0x0) = ::nfs::net::LobbyVtableAddress();
    At<unsigned char>(self, 0x44) = 0;
    return self;
}

// 0x0078E3E0. Three words and a byte to zero, and the object back in eax.
void* NFS_THISCALL Clear_78e3e0(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned char>(self, 0xc) = 0;
    return self;
}

// 0x0078E3F0. Fill the object from five words: a byte at +0x24, two words at
// +0x3C and +0x40, and two strings at +0x00 and +0x25 copied 0x23 and 0x13
// wide. A null string becomes the empty one at 0x00890978 -- the original
// substitutes it, it does not skip the copy. The object comes back in eax.
void* NFS_THISCALL Fill_78e3f0(void* self, const char* first, int flag,
                               const char* second, int fourth, int fifth) {
    At<unsigned char>(self, 0x24) = static_cast<unsigned char>(flag);
    At<int>(self, 0x3c) = fourth;
    At<int>(self, 0x40) = fifth;
    nfs::str::CopyN(reinterpret_cast<char*>(self),
                    first != nullptr ? first : Text(kEmptyText.Address()), 0x23);
    nfs::str::CopyN(reinterpret_cast<char*>(Ptr(self, 0x25)),
                    second != nullptr ? second : Text(kEmptyText.Address()), 0x13);
    return self;
}

// 0x0078E890. Make sure the 0x84-byte buffer at this+0x230 exists and starts
// empty. An existing buffer is left exactly as it is, and the pointer -- the
// new one or the old one -- comes back in eax on both paths.
void* NFS_THISCALL EnsureBuffer_78e890(void* self) {
    if (At<void*>(self, 0x230) == nullptr) {
        void* const block = nfs::memory::HeapAlloc(0x84, 8);
        At<void*>(self, 0x230) = block;
        *static_cast<unsigned char*>(block) = 0;
    }
    return At<void*>(self, 0x230);
}

// -------------------------------------------------------- vtable answers ----

// 0x0078DF40 and 0x0078DFB0, byte for byte the same and both in the vtable at
// 0x0089B230 -- slots nine and ten. Set the state word at this+0x730 to ten
// and answer what it was.
int NFS_THISCALL TakeState_78df40(void* self) {
    const int previous = At<int>(self, 0x730);
    At<int>(self, 0x730) = 0xa;
    return previous;
}

// 0x0078E5D0 and 0x0078E630. Two counters out of a table of three groups that
// stand 0x30 apart: the pair at First and Second inside the group the caller
// names, added together. Group three does not exist -- that index means the
// whole table, all six words of it, in the order the original adds them.
template <unsigned First, unsigned Second>
int NFS_THISCALL SumGroup(void* self, int group) {
    if (group == 3) {
        int total = At<int>(self, Second + 0x60) + At<int>(self, First + 0x60);
        total += At<int>(self, Second + 0x30);
        total += At<int>(self, First + 0x30);
        total += At<int>(self, Second);
        total += At<int>(self, First);
        return total;
    }
    const unsigned base = static_cast<unsigned>(group) * 0x30u;
    return At<int>(self, base + Second) + At<int>(self, base + First);
}

// 0x0078E720. One word out of the same table, at +0x50 of the named group.
// No group here means the whole table: index three walks off the end exactly
// as the original does.
int NFS_THISCALL GroupField50_78e720(void* self, int group) {
    return At<int>(self, static_cast<unsigned>(group) * 0x30u + 0x50u);
}

// ------------------------------------------------ the shared object at 4438 ----

// Four accessors around the same guard: the lock at 0x009B441C, then a
// refcount up on 0x009B4438 through the game's own IAT slot, the work, the
// refcount back down, and the lock released. The work is the only thing that
// differs; the refcount is taken even where nothing is read.

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078E450. Store two words at +0x04 and +0x08.
void NFS_THISCALL StorePair_78e450(void* self, void* first, void* second) {
    ::nfs::thread::SystemMutex::Lock(SharedLock());
    CountThroughSlot(NFS_IMPORT_AT(InterlockedIncrement));
    At<void*>(self, 0x4) = first;
    At<void*>(self, 0x8) = second;
    CountThroughSlot(NFS_IMPORT_AT(InterlockedDecrement));
    ::nfs::thread::SystemMutex::Unlock(SharedLock());
}

// 0x0078E490. The field at +0x14 of whatever this+0x00 points at.
void* NFS_THISCALL FieldLocked_78e490(void* self) {
    ::nfs::thread::SystemMutex::Lock(SharedLock());
    CountThroughSlot(NFS_IMPORT_AT(InterlockedIncrement));
    void* const owner = At<void*>(self, 0x0);
    void* const answer =
        owner != nullptr ? reinterpret_cast<void*>(::nfs::net::FilteredList::CountVisible(::nfs::net::FilteredList::Borrow(owner))) : nullptr;
    CountThroughSlot(NFS_IMPORT_AT(InterlockedDecrement));
    ::nfs::thread::SystemMutex::Unlock(SharedLock());
    return answer;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078E4E0. Element `index` of whatever this+0x00 points at.
void* NFS_THISCALL ElementLocked_78e4e0(void* self, int index) {
    ::nfs::thread::SystemMutex::Lock(SharedLock());
    CountThroughSlot(NFS_IMPORT_AT(InterlockedIncrement));
    void* const owner = At<void*>(self, 0x0);
    void* const answer =
        owner != nullptr ? ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(owner), index)
                         : nullptr;
    CountThroughSlot(NFS_IMPORT_AT(InterlockedDecrement));
    ::nfs::thread::SystemMutex::Unlock(SharedLock());
    return answer;
}

// 0x0078E530. The sub-object at this+0x0C, but only when its first byte is
// set; null otherwise. The original spells that as `neg`/`sbb`/`and`, which is
// the address masked by a word that is all ones exactly when the byte is not
// zero.
void* NFS_THISCALL PayloadLocked_78e530(void* self) {
    ::nfs::thread::SystemMutex::Lock(SharedLock());
    CountThroughSlot(NFS_IMPORT_AT(InterlockedIncrement));
    void* const payload =
        At<unsigned char>(self, 0xc) != 0 ? Ptr(self, 0xc) : nullptr;
    CountThroughSlot(NFS_IMPORT_AT(InterlockedDecrement));
    ::nfs::thread::SystemMutex::Unlock(SharedLock());
    return payload;
}

// 0x0078DF60 is not replaced here but in cwebofferug22.cpp. Its body copies
// 0x11C bytes from the caller's buffer into this+0xFC with `rep movsd`.

}  // namespace nfs::net

NFS_BIND_CODE(0x0078c490, nfs::net::CountThrees_78c490);
NFS_DIAGNOSTIC_CODE(0x0078c490, nfs::net::CountThrees_78c490);
NFS_BIND_CODE(0x0078c4e0, nfs::net::HasEntries_78c4e0);
NFS_DIAGNOSTIC_CODE(0x0078c4e0, nfs::net::HasEntries_78c4e0);
NFS_BIND_CODE(0x0078c580, nfs::net::DrainIfFilled_78c580);
NFS_DIAGNOSTIC_CODE(0x0078c580, nfs::net::DrainIfFilled_78c580);
NFS_BIND_CODE(0x0078c640, nfs::net::ReleaseLocked_78c640);
NFS_DIAGNOSTIC_CODE(0x0078c640, nfs::net::ReleaseLocked_78c640);
NFS_BIND_CODE(0x0078c680, nfs::net::Stop_78c680);
NFS_DIAGNOSTIC_CODE(0x0078c680, nfs::net::Stop_78c680);
NFS_BIND_CODE(0x0078c6a0, nfs::net::PrintCounter_78c6a0);
NFS_DIAGNOSTIC_CODE(0x0078c6a0, nfs::net::PrintCounter_78c6a0);
NFS_BIND_CODE(0x0078c8e0, nfs::net::FirstFreeSlot_78c8e0);
NFS_DIAGNOSTIC_CODE(0x0078c8e0, nfs::net::FirstFreeSlot_78c8e0);
NFS_BIND_CODE(0x0078c900, nfs::net::SlotNameTaken_78c900);
NFS_DIAGNOSTIC_CODE(0x0078c900, nfs::net::SlotNameTaken_78c900);
NFS_BIND_CODE(0x0078c940, nfs::net::FindSlotByName_78c940);
NFS_DIAGNOSTIC_CODE(0x0078c940, nfs::net::FindSlotByName_78c940);
NFS_BIND_CODE(0x0078c990, nfs::net::ClearSlotByName_78c990);
NFS_DIAGNOSTIC_CODE(0x0078c990, nfs::net::ClearSlotByName_78c990);

NFS_BIND_CODE(0x0078cb70, nfs::net::ShowClearedLine<0xade22a0eu, NFS_COPY_LOCATION(sharedZeroSentinel), 0x99c73215u>);
NFS_DIAGNOSTIC_CODE(0x0078cb70, nfs::net::ShowClearedLine<0xade22a0eu, NFS_COPY_LOCATION(sharedZeroSentinel), 0x99c73215u>);
NFS_BIND_CODE(0x0078cbf0, nfs::net::ShowClearedLine<0xd0ba5d76u, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);
NFS_DIAGNOSTIC_CODE(0x0078cbf0, nfs::net::ShowClearedLine<0xd0ba5d76u, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);
NFS_BIND_CODE(0x0078cc70, nfs::net::ShowLine<0xd0ba5d76u, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);
NFS_DIAGNOSTIC_CODE(0x0078cc70, nfs::net::ShowLine<0xd0ba5d76u, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);
NFS_BIND_CODE(0x0078ccd0, nfs::net::ShowLine<0x924cf95eu, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);
NFS_DIAGNOSTIC_CODE(0x0078ccd0, nfs::net::ShowLine<0x924cf95eu, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);
NFS_BIND_CODE(0x0078cd30, nfs::net::ShowKeyLine_78cd30);
NFS_DIAGNOSTIC_CODE(0x0078cd30, nfs::net::ShowKeyLine_78cd30);
NFS_BIND_CODE(0x0078cd80, nfs::net::ShowLine<0x6c02f6e1u, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);
NFS_DIAGNOSTIC_CODE(0x0078cd80, nfs::net::ShowLine<0x6c02f6e1u, NFS_COPY_LOCATION(rdata_0089AE20), 0x99c73215u>);

NFS_BIND_CODE(0x0078ce40, nfs::net::BuddyCore_clearEAMStatusIcons);
NFS_DIAGNOSTIC_CODE(0x0078ce40, nfs::net::BuddyCore_clearEAMStatusIcons);
NFS_BIND_CODE(0x0078ce70, nfs::net::CountLobbyPeers);
NFS_DIAGNOSTIC_CODE(0x0078ce70, nfs::net::CountLobbyPeers);
NFS_BIND_CODE(0x0078cf80, nfs::net::ReadRecord_78cf80);
NFS_DIAGNOSTIC_CODE(0x0078cf80, nfs::net::ReadRecord_78cf80);
NFS_BIND_CODE(0x0078d070, nfs::net::Send_78d070);
NFS_DIAGNOSTIC_CODE(0x0078d070, nfs::net::Send_78d070);
NFS_BIND_CODE(0x0078d0c0, nfs::net::Report_78d0c0);
NFS_DIAGNOSTIC_CODE(0x0078d0c0, nfs::net::Report_78d0c0);
NFS_BIND_CODE(0x0078d1b0, nfs::net::CWebOffer_Initialise);
NFS_DIAGNOSTIC_CODE(0x0078d1b0, nfs::net::CWebOffer_Initialise);
NFS_BIND_CODE(0x0078d1f0, nfs::net::CWebOffer_Start);
NFS_DIAGNOSTIC_CODE(0x0078d1f0, nfs::net::CWebOffer_Start);
NFS_BIND_CODE(0x0078d650, nfs::net::ResolveName_78d650);
NFS_DIAGNOSTIC_CODE(0x0078d650, nfs::net::ResolveName_78d650);
NFS_BIND_CODE(0x0078d6a0, nfs::net::Tag_78d6a0);
NFS_DIAGNOSTIC_CODE(0x0078d6a0, nfs::net::Tag_78d6a0);
NFS_BIND_CODE(0x0078d6b0, nfs::net::Construct_78d6b0);
NFS_DIAGNOSTIC_CODE(0x0078d6b0, nfs::net::Construct_78d6b0);
NFS_BIND_CODE(0x0078df40, nfs::net::TakeState_78df40);
NFS_DIAGNOSTIC_CODE(0x0078df40, nfs::net::TakeState_78df40);
NFS_BIND_CODE(0x0078dfb0, nfs::net::TakeState_78df40);
NFS_DIAGNOSTIC_CODE(0x0078dfb0, nfs::net::TakeState_78df40);
NFS_BIND_CODE(0x0078e3e0, nfs::net::Clear_78e3e0);
NFS_DIAGNOSTIC_CODE(0x0078e3e0, nfs::net::Clear_78e3e0);
NFS_BIND_CODE(0x0078e3f0, nfs::net::Fill_78e3f0);
NFS_DIAGNOSTIC_CODE(0x0078e3f0, nfs::net::Fill_78e3f0);
NFS_BIND_CODE(0x0078e450, nfs::net::StorePair_78e450);
NFS_DIAGNOSTIC_CODE(0x0078e450, nfs::net::StorePair_78e450);
NFS_BIND_CODE(0x0078e490, nfs::net::FieldLocked_78e490);
NFS_DIAGNOSTIC_CODE(0x0078e490, nfs::net::FieldLocked_78e490);
NFS_BIND_CODE(0x0078e4e0, nfs::net::ElementLocked_78e4e0);
NFS_DIAGNOSTIC_CODE(0x0078e4e0, nfs::net::ElementLocked_78e4e0);
NFS_BIND_CODE(0x0078e530, nfs::net::PayloadLocked_78e530);
NFS_DIAGNOSTIC_CODE(0x0078e530, nfs::net::PayloadLocked_78e530);
NFS_BIND_CODE(0x0078e5d0, nfs::net::SumGroup<0x34u, 0x3cu>);
NFS_DIAGNOSTIC_CODE(0x0078e5d0, nfs::net::SumGroup<0x34u, 0x3cu>);
NFS_BIND_CODE(0x0078e630, nfs::net::SumGroup<0x38u, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x0078e630, nfs::net::SumGroup<0x38u, 0x40u>);
NFS_BIND_CODE(0x0078e720, nfs::net::GroupField50_78e720);
NFS_DIAGNOSTIC_CODE(0x0078e720, nfs::net::GroupField50_78e720);
NFS_BIND_CODE(0x0078e890, nfs::net::EnsureBuffer_78e890);
NFS_DIAGNOSTIC_CODE(0x0078e890, nfs::net::EnsureBuffer_78e890);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x00414170, nfs::net::Clear_78e3e0);
NFS_DIAGNOSTIC_CODE(0x00414170, nfs::net::Clear_78e3e0);
