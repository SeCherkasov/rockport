#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/session/session_race_settings.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/race/database/race_database.h"
#include "game/frontend/packages/fepackage.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/legacy/blankrecord.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/text/game_language.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/widgets/feobject.h"
#include "game/race/parameters/race_parameters.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/text/textinputtracker.h"
#include <stdarg.h>

#include "core/hash.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/string/string.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "game/frontend/legacy/infractions.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
using VSPrintfFn = int(char* buffer, const char* format, void* arguments);
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void* AcquireSharedRecord_634370();
}  // namespace nfs::frontend
namespace nfs::math {
void NFS_THISCALL ShiftAttachedRows(void* self, char reversed);
}  // namespace nfs::math
namespace nfs::race {
}  // namespace nfs::race


// Small front-end bodies out of the 0x00568000..0x0056E400 block, the ones
// that do their own work and then make one or two plain calls out of it.
//
// What holds them together is the shape rather than the subsystem: each is a
// leaf of the menu and flow layer -- a vtable slot that answers one message, a
// setter that tells the notifier about a field it just changed, a name that is
// looked up in the string chunk. They call outwards once or twice and no
// deeper.
//
// Half of what they reach is ours already and is called by name; the
// declarations for that half are copied word for word from the definitions, so
// that a signature drifting apart is a build error and not a wrong call. The
// rest is still the original's and is reached by address, with the convention
// read off the disassembly rather than assumed.
//
// Two things in here were read carefully and are worth pointing at. The
// notifier at 0x00516C90 and its sister at 0x00516C50 never touch ecx
// themselves -- they hand it straight on to 0x00516BE0 -- so they are thiscall
// even though nothing in their own bodies says so; declaring them stdcall
// would leave whatever our caller had in ecx standing in for the notifier
// object. And the two `rep stos` fills are written with __builtin_memset, the
// same stand-in fastmem.cpp uses for the same instruction.

// ------------------------------------------------------------- ours ----

namespace nfs::math {
float StepOfRevs(float value);
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math

namespace nfs::str {
// Defined in string/format.cpp; string.h does not carry it.
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
}  // namespace nfs::str

namespace nfs::message {
void* NFS_THISCALL InitId_56b2f0(void* self);
void* NFS_THISCALL InitId_56b3c0(void* self);
}  // namespace nfs::message

namespace nfs::world {
void* FindByCode_722840(int code);
}  // namespace nfs::world

namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
bool Matches_514da0(const void* object, const void* expected);
void MarkSubtree(void* node);
void ClearSubtree(void* node);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
void* SelectByName(const char* name, const void* key);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// ------------------------------------------------- the original's side ----

// 0x00516C90 and 0x00516C50. Two ways into the same notifier at 0x00516BE0:
// the first fills the fourth word with 0xFF and picks the third from its own
// argument, the second passes -1 and takes three of its own. Neither reads ecx
// and both leave it exactly as it came for 0x00516BE0 to use as `this`, which
// is what makes them thiscall here. Three arguments each, `ret 0xc`.
using NotifyKeyed = unsigned NFS_THISCALL(void*, unsigned, void*, int);

// The two globals every notification in this file is posted to.
void* Notifier() { return NFS_OBJ(publishedFrontendController); }
void* Session() { return NFS_OBJ(bss_0091CF90, .field_00); }

unsigned NFS_THISCALL NotifyKeyedAt(unsigned address, void* self, unsigned key,
                                    void* subject, int extra) {
    return CodeAt<NotifyKeyed>(address)(self, key, subject, extra);
}

}  // namespace

// 0x005699F0. A needle angle: the reading divided by the step it sits on,
// clamped into 0..1 and mapped onto 87.5 degrees starting 43 below zero.
//
// Both clamps are read off fnstsw rather than off a jump. The first tests
// ah&0x05 for parity, which is even for greater, equal and unordered alike, so
// only a value strictly below zero is raised; the second tests ah&0x41 and
// keeps everything but a value strictly above one. Written with < and > the
// two land the same way round, NaN included.
// The answer is wide, and so is everything on the way to it. Both exits end
// `fmul DWORD PTR ds:0x8a0610; fsub DWORD PTR ds:0x8a060c; ret 0x8`
// (0x00569A16 and 0x00569A3A), so the value goes back on the coprocessor
// stack at its own width; the quotient `fdivr` leaves at 0x005699FA is never
// stored to four bytes either -- it is compared and multiplied where it lies.
// A `float` here would ask GCC to round both.
long double NFS_STDCALL NeedleAngle_5699f0(float reading, float revs) {
    long double ratio = reading / ::nfs::math::StepOfRevs(revs);
    // The four numbers are read where the original reads them -- 0.0 at
    // 0x00890968, 1.0 at 0x0089096C, 87.5 at 0x008A0610 and 43.0 at
    // 0x008A060C. Written as literals GCC folds each clamped arm into its
    // finished answer (`flds -43.0`, `flds 44.5`) and the multiply and the
    // subtract disappear from those two paths; the original does them there
    // as well, on the coprocessor stack.
    if (ratio < NFS_OBJ(sharedFloatZero)) {
        ratio = NFS_OBJ(sharedFloatZero);
    } else if (ratio > NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        ratio = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    return ratio * NFS_OBJ(rdata_008A0610, .field_00) - NFS_OBJ(rdata_008A060C);
}

// 0x00569A50. Four keys in a row at +0x3C have to be there, and the entry at
// +0x38 has to carry one of two others, before the third key is selected on
// it. Any one of the four missing and nothing happens at all.
//
// The single stack argument is never read. It is in the signature because
// dropping it would change what the caller leaves behind.
void NFS_THISCALL Infractions_RequestInfraction(void* self, void* /*unused*/) {
    auto* const infractions = static_cast<::nfs::frontend::Infractions*>(self);
    const void* const gate = reinterpret_cast<const void*>(0x0016a259u);
    for (unsigned index = 0; index < 4; ++index) {
        if (!::nfs::frontend::Matches_514da0(At<void*>(self, 0x3c + index * 4u),
                                             gate)) {
            return;
        }
    }

    const bool matched =
        ::nfs::frontend::Matches_514da0(
            infractions->field_38, reinterpret_cast<const void*>(0x5079c8f8u)) ||
        ::nfs::frontend::Matches_514da0(
            infractions->field_38, reinterpret_cast<const void*>(0x03826a28u));
    if (matched) {
        ::nfs::frontend::SelectEntryByKey(
            infractions->field_38, reinterpret_cast<const void*>(0x033113acu), 1);
    }
}

// 0x00569B60. Look a name up by the key and clear whatever comes back. A null
// answer goes into ClearSubtree as it stands; the original does not check it
// and neither does this.
void NFS_THISCALL ClearNamed_569b60(void* self) {
    ::nfs::frontend::ClearSubtree(::nfs::frontend::SelectByName(
        At<const char*>(self, 0x10),
        reinterpret_cast<const void*>(0x2347122au)));
}

// 0x00569B80. Two messages, one byte: the first raises the flag the shared
// getter points at, the second lowers it. Anything else falls straight through.
// Four stack arguments, of which only the first is read.
void NFS_THISCALL HandleFlag_569b80(void* /*self*/, unsigned message,
                                    unsigned /*a*/, unsigned /*b*/,
                                    unsigned /*c*/) {
    if (message == 0x83323aebu) {
        ::nfs::frontend::FEManager::Current()->controllerPromptsBlocked = 1;
        return;
    }
    if (message == 0xc7d61ac7u) {
        ::nfs::frontend::FEManager::Current()->controllerPromptsBlocked = 0;
    }
}

// 0x00569BB0. Is the fade screen up? One lookup by name and key, turned into a
// byte.
bool ScreenIsUp_569bb0() {
    using MatchByName = char(const char*, unsigned, unsigned);
    return ::nfs::CodeAt<MatchByName>(0x00524a10u)(
               Text(NFS_AT(rdata_00897404)), 0x027ff2dcu, 0x5079c8f8u) != 0;
}

// 0x00569EC0. Four words of the pending screen request into the session, then
// the request itself. The session pointer is re-read out of the global before
// every one of the four stores, which is how the original does it and is kept
// that way: the stores go into the object the global names at that moment.
//
// The first argument is never read.
unsigned ArmScreen_569ec0(unsigned /*unused*/, unsigned tag, void* buffer,
                          void* owner, unsigned mode) {
    At<unsigned>(Session(), 0x324) = mode;
    At<void*>(Session(), 0x318) = buffer;
    At<void*>(Session(), 0x31c) = owner;
    At<unsigned>(Session(), 0x328) = tag;

    using OpenFn = unsigned NFS_THISCALL(void*, const char*, void*, void*, char);
    return ::nfs::frontend::ScreenPackageStack::PushAs<OpenFn>(
        Notifier(), ::nfs::frontend::BootFlowManager::KeyboardPackage(), nullptr, nullptr, 0);
}

// 0x00569F20. Tear the screen back down. The flag decides two things at once:
// whether the 0x9C-byte block behind +0x318 is wiped first, and which of the
// two owners at +0x324 and +0x320 the notification names.
//
// The wipe is `rep stosd` over 0x27 words in the original.
void NFS_THISCALL DisarmScreen_569f20(void* self, char wipe) {
    if (wipe != 0) {
        __builtin_memset(At<void*>(self, 0x318), 0, 0x27u * 4u);
    }

    const unsigned subject =
        At<unsigned>(At<void*>(At<void*>(self, 0x31c), 0x3c), 0xc);
    const unsigned owner = wipe == 1 ? At<unsigned>(self, 0x324)
                                     : At<unsigned>(self, 0x320);

    PostScreenEvent(
        Notifier(), reinterpret_cast<void*>(owner),
        reinterpret_cast<const char*>(subject), 0xff);
    ::nfs::frontend::ScreenPackageStack::PopAs<unsigned NFS_THISCALL(void*, int)>(Notifier(), 1);

    NFS_OBJ(bss_0091CF34) = 0;
    NFS_OBJ(bss_0091CF30) = 0;
}

// Apply the selected or ordinary colors to the row and its label.
void NFS_THISCALL SkinRow_569fb0(void* self, unsigned row, char selected) {
    static_cast<FEObject*>(At<void*>(self, 0x48 + row * 4u))->SetColor(
        reinterpret_cast<const int*>(selected != 0 ? NFS_AT(bss_0091D914)
                                                   : NFS_AT(bss_0091D484)),
        0);
    static_cast<FEObject*>(At<void*>(self, 0x1b0 + row * 4u))->SetColor(
        reinterpret_cast<const int*>(selected != 0 ? NFS_AT(bss_0091D8D8)
                                                   : NFS_AT(bss_0091D8EC)),
        0);
}

// 0x0056A3C0. The record the index at +0x1D4 names, out of the global table.
void* NFS_THISCALL CurrentRecord_56a3c0(void* self) {
    return ::nfs::race::RecordAt_5dbed0(Global<void*>(::nfs::race::PublishedRaceStatus::Address()),
                                        At<unsigned>(self, 0x1d4));
}

// 0x0056A3E0. A message filter. Three messages reach the one test that matters
// -- is the name at +0x10 already showing that key -- and two of the three have
// to get past a count and a pointer first. The answer is -1 for "swallowed"
// and the caller's own word for "carry on", which is what the rest of this
// vtable answers as well.
int NFS_THISCALL FilterMessage_56a3e0(void* self, unsigned message,
                                      int fallthrough) {
    auto* const obj = static_cast<::nfs::frontend::PostRaceResultsScreen*>(self);
    if (message == 0x4a805994u || message == 0x9afa53a7u) {
        if (obj->field_1cc <= 1) {
            return -1;
        }
        if (At<void*>(self, 0x1e4) == nullptr) {
            return -1;
        }
    } else if (message != 0x7b6b89d7u) {
        return fallthrough;
    }

    using MatchByName = char(const char*, unsigned, unsigned);
    if (::nfs::CodeAt<MatchByName>(0x00524a10u)(At<const char*>(self, 0x10),
                                             0x57efb2fbu, 0x0016a259u) != 0) {
        return -1;
    }
    return fallthrough;
}

// 0x0056AEC0. Raise one bit on the node the session is pointing at, and answer
// whether it was raised. Everything in front of that is a guard: the object at
// 0x0091E004 has to be there and quiet, the session has to have its own bit
// set, the mode has to be 1, and the node's own flags have to say bit 5 is on
// and bit 19 is not.
//
// `add ecx,0xa8` sets the flags the branch reads, so the test is on the sum
// and not on the pointer that went into it. It is written on the sum here for
// the same reason.
bool RaiseNodeBit_56aec0(int mode) {
    bool quiet = false;
    void* const watched = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    const auto* database = static_cast<const ::nfs::race::RaceDatabase*>(watched);
    if (database != nullptr && ::nfs::race::RaceDatabase::ReadStartupRace(database) == nullptr) {
        quiet = true;
    }

    void* const session = Session();
    if ((At<unsigned char>(session, 0x12c) & 1u) == 0) {
        return false;
    }
    if (!quiet) {
        return false;
    }
    if (mode != 1) {
        return false;
    }

    const unsigned node = At<unsigned>(session, 0x10) + 0xa8u;
    if (node == 0) {
        return false;
    }

    unsigned flags = *reinterpret_cast<unsigned*>(node + 4u);
    if (((flags >> 5) & 1u) == 0) {
        return false;
    }
    if (((flags >> 0x13) & 1u) != 0) {
        return false;
    }
    flags |= 0x00080000u;
    *reinterpret_cast<unsigned*>(node + 4u) = flags;
    return true;
}

// 0x0056AF70. Enter once and only once: the byte at +0x38 is both the guard
// and the record that it happened. The shared byte pair behind 0x00516E10 is
// used as a scratch handover -- its second byte is raised, its first is taken
// into +0x39 and then cleared. The getter is called three separate times, as
// the original calls it.
void NFS_THISCALL EnterOnce_56af70(void* self) {
    if (At<unsigned char>(self, 0x38) != 0) {
        return;
    }
    At<unsigned char>(self, 0x38) = 1;

    NotifyKeyedAt(CodeAddress(0x00516c90u), Notifier(), 0x9938a38fu, nullptr,
                  0);

    ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    At<unsigned char>(self, 0x39) =
        ::nfs::frontend::FEManager::Current()->controllerPromptsBlocked;
    ::nfs::frontend::FEManager::Current()->controllerPromptsBlocked = 0;
}

namespace {

// The shape behind 0x0056B0F0 and its neighbours: one key on the name at
// +0x10, with a second key or a plain 1 as the qualifier. 0x00524920 takes its
// four on the stack and leaves them for the caller.

void AnnounceOn(const char* name, unsigned qualifier) {
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(name, 0x3248e720u, qualifier, 1);
}

}  // namespace

// 0x0056B0F0. Announce the key on the name at +0x10.
void NFS_THISCALL Announce_56b0f0(void* self) {
    AnnounceOn(At<const char*>(self, 0x10), 0x001ca7c0u);
}

// 0x0056B110. The same with the other qualifier, and the slot at +0x34 let go
// afterwards.
void NFS_THISCALL AnnounceAndDrop_56b110(void* self) {
    AnnounceOn(At<const char*>(self, 0x10), 0x0016a259u);
    At<unsigned>(self, 0x34) = 0;
}

// 0x0056B140. Byte for byte the body of 0x0056B0F0 with one stack argument it
// never reads -- a different vtable slot for the same announcement.
void NFS_THISCALL AnnounceSlot_56b140(void* self, void* /*unused*/) {
    AnnounceOn(At<const char*>(self, 0x10), 0x001ca7c0u);
}

// 0x0056B160. The same announcement made about somebody else, and skipped when
// there is nobody.
void AnnounceOther_56b160(void* other) {
    if (other == nullptr) {
        return;
    }
    AnnounceOn(At<const char*>(other, 0x10), 0x001ca7c0u);
}

namespace {

// 0x0056B400 and 0x0056B430 both build a sixteen-byte message on the stack,
// hand it to the poster at 0x00654AF0 with its own tag word, and answer
// nothing. The original opens 0x18 bytes: the tag and a pointer to it in front
// of the message, and the pointer is written and never read.
using MessageInit = void* NFS_THISCALL(void*);
using PostFn = void NFS_THISCALL(void*, unsigned);

void PostBuilt(MessageInit* init, unsigned tag) {
    unsigned char message[0x10];
    ::nfs::CodeAt<PostFn>(0x00654af0u)(init(message), tag);
}

}  // namespace

// 0x0056B400. Post MAcceptEnterCareerEvent.
void PostAccept_56b400() {
    PostBuilt(&::nfs::message::InitId_56b2f0, 0x20d60dbfu);
}

// 0x0056B430. Post MDeclineEnterCareerEvent, under the same tag.
void PostDecline_56b430() {
    PostBuilt(&::nfs::message::InitId_56b3c0, 0x20d60dbfu);
}

// 0x0056B770. Remember a name in the 0x40-byte buffer that starts out holding
// "unknown", and raise the byte that says it has been set. The flag goes up
// before the copy, as it does in the original.
void RememberName_56b770(const char* name) {
    MovieRequestState::SetHasCompletionName(true);
    ::nfs::str::CopyN(MovieRequestState::CompletionName(), name, 0x40);
}

// 0x0056B790. 0x00569B60 with the other key and one stack argument it never
// reads.
void NFS_THISCALL ClearNamed_56b790(void* self, void* /*unused*/) {
    ::nfs::frontend::ClearSubtree(::nfs::frontend::SelectByName(
        At<const char*>(self, 0x10),
        reinterpret_cast<const void*>(0x505e82bfu)));
}

// 0x0056BC00. Is that key in the string chunk at all? The lookup hands its key
// in edx and reads nothing out of eax, so the register that stands for eax is
// filled with a zero here as it is everywhere else the lookup is called.
bool HasString_56bc00(unsigned key) {
    return ::nfs::frontend::FindByHash(0, key) != 0;
}

// 0x0056BC30. Copy the string that key names into a bounded buffer, falling
// back on the one string that is always there. The original rewrites its own
// argument slots and tail-jumps into the copy, which is why the count arrives
// second and the key third.
char* CopyString_56bc30(char* destination, unsigned count, unsigned key) {
    unsigned found = ::nfs::frontend::FindByHash(0, key);
    if (found == 0) {
        found = ::nfs::frontend::FindByHash(0, 0x9bb9ccc3u);
    }
    return ::nfs::str::CopyN(destination, reinterpret_cast<const char*>(found),
                             count);
}

// 0x0056BC80. Format one float into a buffer and then localise the decimal
// point: with a language set that is neither zero nor eight, every '.' in the
// result becomes ','.
//
// The scan walks to the terminator by looking one byte ahead, so the last
// character is examined before the loop ends. The second argument is the size
// the formatter is handed and ignores.
void FormatNumber_56bc80(char* destination, int size, const char* format,
                         float value) {
    ::nfs::str::FormatIgnoringSize(destination, size, format, value);

    const unsigned language = ::nfs::text::GameLanguage::Current();
    if (language == 0 || language == 8 || destination[0] == '\0') {
        return;
    }
    for (char* cursor = destination;;) {
        if (*cursor == '.') {
            *cursor = ',';
        }
        const char next = cursor[1];
        ++cursor;
        if (next == '\0') {
            return;
        }
    }
}

// 0x0056BCD0. The string for a place in a table of ten, with ten past the end
// having a key of its own. The remainder picks the key out of the word array
// at 0x008F41CC; a value of exactly ten skips the division and takes the
// eleventh key.
unsigned OrdinalString_56bcd0(unsigned value) {
    unsigned key;
    if (value == 0xau) {
        key = 0xbcdd9448u;
    } else {
        key = reinterpret_cast<const unsigned*>(NFS_AT(data_008F41CC))[value % 10u];
    }

    const unsigned found = ::nfs::frontend::FindByHash(0, key);
    if (found != 0) {
        return found;
    }
    return ::nfs::frontend::FindByHash(0, 0x9bb9ccc3u);
}

// 0x0056C060. Give a character code a place in the page's glyph table.
//
// The converter at 0x0056BE80 is tried first: it takes a zero-terminated list
// of words, writes bytes into a four-byte buffer and answers whether it could.
// If it could, the code is already reachable and nothing is added. Otherwise a
// code from 0xFF80 up is wrapped into 0x80..0xFF, a code below 0x100 claims
// its own slot if that slot is empty, and everything else takes the first free
// slot in the high half -- or, if there is none, goes on the end and raises the
// count.
//
// The original builds both little buffers on its own frame, the word list on
// top of its incoming argument slot; the code is kept in a register across the
// call, so the two are separate storage here and nothing is lost by it.
void NFS_THISCALL PlaceGlyph_56c060(void* self, unsigned code) {
    unsigned short source[2];
    source[0] = static_cast<unsigned short>(code);
    source[1] = 0;
    unsigned char converted[4];

    // 0x0056BE80 is ours (`nfs::frontend::EncodeText_56be80`) and the
    // original reaches it by address, so this is `CodeAt`. The answer is
    // an int and not a char: the tail is `xor eax,eax; test cl,cl;
    // sete al`, which fills the whole of eax with nought or one.
    using ConvertFn = int NFS_THISCALL(void*, void*, int, void*);
    if (::nfs::CodeAt<ConvertFn>(0x0056be80u)(self, converted, 4, source) != 0) {
        return;
    }

    unsigned short slot = static_cast<unsigned short>(code);
    if (slot >= 0xff80u) {
        slot = static_cast<unsigned short>(slot + 0x100u);
    }

    unsigned short* const table =
        reinterpret_cast<unsigned short*>(static_cast<unsigned char*>(self) + 4);
    if (slot < 0x100u && table[slot] == 0) {
        table[slot] = slot;
        return;
    }

    for (unsigned index = 0x80u; index < 0x100u; ++index) {
        if (table[index] == 0) {
            table[index] = slot;
            return;
        }
    }

    const unsigned count = At<unsigned>(self, 0);
    table[count] = slot;
    At<unsigned>(self, 0) = count + 1;
}

// 0x0056C660. A message filter over the value the lookup at 0x00515EF0 finds
// for the name at +0x10. Two messages ask for that value to be taken; one asks
// only whether the byte at +0x264 is up. -1 swallows the message, the caller's
// own word carries it on.
//
// The lookup is done again for every field read, three times in all, because
// that is what the original does -- it never keeps the answer.
int NFS_THISCALL FilterValue_56c660(void* self, unsigned message,
                                    int fallthrough) {
    using LookupFn = void*(void*);

    if (message == 0x480c9a58u) {
        return At<unsigned char>(self, 0x264) != 0 ? fallthrough : -1;
    }
    if (message != 0x48122792u && message != 0x4ac5e165u) {
        return fallthrough;
    }

    if (::nfs::CodeAt<LookupFn>(0x00515ef0u)(At<void*>(self, 0x10)) == nullptr) {
        return -1;
    }
    if (At<unsigned>(::nfs::CodeAt<LookupFn>(0x00515ef0u)(At<void*>(self, 0x10)),
                     0x10) == At<unsigned>(self, 0x30)) {
        return -1;
    }
    At<unsigned>(self, 0x30) = At<unsigned>(
        ::nfs::CodeAt<LookupFn>(0x00515ef0u)(At<void*>(self, 0x10)), 0x10);
    return fallthrough;
}

// 0x0056C740. A forwarder into the game's vsprintf that takes all three of its
// arguments in registers: MSVC handed them out itself and no standard
// convention says so. The original pushes eax, ecx, edx in that order, so the
// destination arrived in edx, the format in ecx and the argument list in eax --
// which under regparm(3), where the three are eax, edx, ecx in order, makes the
// list the first parameter and the destination the second.
int NFS_REGPARM3 VFormat_56c740(va_list arguments, char* destination,
                                const char* format) {
    using VFormatFn = int(char*, const char*, va_list);
    return ::nfs::Named<VSPrintfFn>(&::nfs::str::VSPrintf)(destination, format, arguments);
}

// 0x0056C910. The quit key, and only in one of the six modes. Q or q closes the
// screen, but not while the byte at +0x410 is up with a live pointer behind
// +0x414 -- a movie is running and the key belongs to it.
void NFS_THISCALL QuitKey_56c910(void* self, unsigned key) {
    if (NFS_OBJ(publishedGameFlow, .state) != 3) {
        return;
    }
    if (static_cast<const TextInputTracker*>(self)->HasActiveField()) {
        return;
    }
    if (key != 0x71u && key != 0x51u) {
        return;
    }
    PostScreenEvent(Notifier(), reinterpret_cast<void*>(0x62799a4cu), nullptr, 0xff);
}

// 0x0056D170. Point the caller's collection reference at the one that lives
// 0x0C into the object at +0x08, and say it worked. The answer is a constant:
// nothing on the way can fail.
bool NFS_THISCALL BindRef_56d170(void* self, void* target) {
    static_cast<::nfs::attrib::CollectionRef*>(target)->AssignFrom(
        reinterpret_cast<const ::nfs::attrib::CollectionRef*>(
            static_cast<unsigned char*>(At<void*>(self, 0x8)) + 0xc));
    return true;
}


// 0x0056D900. Fill a 0x4000-byte block and answer the byte after it. With the
// object at 0x0091E00C there the filling is its business; without it the block
// is zeroed on the spot -- `rep stosd` over 0x1000 words in the original.
//
// Two stack arguments, of which only the first is read, and the callee clears
// them: this is a slot in a table of block handlers that all take the pair.
void* NFS_STDCALL FillBlock_56d900(void* block, unsigned /*unused*/) {
    void* const owner = ::nfs::attrib::GameplayManager::Current();
    if (owner != nullptr) {
        static_cast<attrib::GameplayManager*>(owner)->SaveGameplayData(block, 0x4000u);
    } else {
        ::nfs::ZeroWordsBlock(block, 0x1000u);
    }
    return static_cast<unsigned char*>(block) + 0x4000u;
}

// 0x0056D980. The sister of the one above with the other handler behind it, and
// with nothing at all to do when the object is not there.
void* NFS_STDCALL CheckBlock_56d980(void* block, unsigned /*unused*/) {
    void* const owner = ::nfs::attrib::GameplayManager::Current();
    if (owner != nullptr) {
        static_cast<attrib::GameplayManager*>(owner)->LoadGameplayData(block, 0x4000u);
    }
    return static_cast<unsigned char*>(block) + 0x4000u;
}

// 0x0056D9B0. The guarded vector-constructor iterator over the 0x96 objects of
// four bytes that start 0x12 into this one.
void NFS_THISCALL CtorRange_56d9b0(void* self) {
    ::nfs::array::DestroyElements(
        static_cast<unsigned char*>(self) + 0x12u, 0x4u, 0x96,
        &DestroyBlankRecord);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using HashStringFn = decltype(::nfs::HashString);

// 0x0056DC00. Is the loaded track the one this build was made for? The version
// word the object at +0x1968 answers with is held against the hash of "1.8.1".
// Both zero exits are the same byte, so the answer is a byte and not a word.
bool VersionMatches_56dc00() {
    void* const root = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (root == nullptr) {
        return false;
    }
    void* const holder = At<void*>(root, 0x1968);
    if (holder == nullptr) {
        return false;
    }
    const unsigned found =
        static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(holder)->EventHash());
    return found == ::nfs::Named<HashStringFn>(&::nfs::HashString)(Text(NFS_AT(rdata_008A0490)));
}

// 0x0056DCB0. Roll the seven bytes of one random opponent. Six of them are
// drawn and one is a constant; the byte at +0x04 is the only one the kind
// argument reaches, and it is drawn from a wider range for kind 1, copied from
// the +0x07 draw for kind 3, and left at 1 for everything else.
//
// The draws are made in the order the original makes them: the constant at
// +0x0B first, then four calls, and the stores fall between them.
void NFS_STDCALL RollOpponent_56dcb0(void* out, int kind) {
    At<unsigned char>(out, 0xb) = 1;
    At<unsigned char>(out, 0x9) =
        static_cast<unsigned char>(::nfs::math::RandomBelow(4));
    At<unsigned char>(out, 0x8) = 1;

    const unsigned char drawn =
        static_cast<unsigned char>(::nfs::math::RandomBelow(3) + 1);
    At<unsigned char>(out, 0x7) = drawn;

    if (kind == 1) {
        At<unsigned char>(out, 0x4) =
            static_cast<unsigned char>(::nfs::math::RandomBelow(5) + 1);
    } else if (kind == 3) {
        At<unsigned char>(out, 0x4) = drawn;
    } else {
        At<unsigned char>(out, 0x4) = 1;
    }

    At<unsigned char>(out, 0xa) =
        static_cast<unsigned char>(::nfs::math::RandomBelow(4));
    At<unsigned char>(out, 0x5) =
        static_cast<unsigned char>(::nfs::math::RandomBelow(1));
}

// 0x0056DDD0. Three answers about the record the code at 0x00904FB8 names: 1
// when its bit 0 is up, 0 when bit 0 is down and bit 2 is up, and -1 both when
// there is no record and when neither bit is there.
int RecordState_56ddd0() {
    void* const record =
        ::nfs::world::FindByCode_722840(static_cast<int>(race::SessionRaceSettings::Current().trackCode));
    if (record == nullptr) {
        return -1;
    }
    const unsigned flags = At<unsigned>(record, 0x94);
    if ((flags & 1u) != 0) {
        return 1;
    }
    if ((flags & 4u) == 0) {
        return -1;
    }
    return 0;
}

// 0x0056E100. Three place names to their keys, and zero for anything else. The
// comparison is the case-insensitive one.
unsigned NFS_THISCALL cFrontendDatabase_GetSafehouseIconHash(void* /*self*/, const char* name) {
    if (::nfs::str::CompareNoCase(name, Text(NFS_AT(rdata_008A0554))) == 0) {  // "carlot"
        return 0x4eaee18bu;
    }
    if (::nfs::str::CompareNoCase(name, Text(NFS_AT(safehouseLocationToken))) == 0) {  // "safehouse"
        return 0x0ed39f69u;
    }
    if (::nfs::str::CompareNoCase(name, Text(NFS_AT(rdata_008A0548))) == 0) {  // "customshop"
        return 0x0cf07089u;
    }
    return 0;
}

// 0x0056E290. How much room one record needs. The call in front of it is what
// makes the table exist -- the answer is a fixed address and the count read out
// of it is handed to a getter of ours that ignores it and answers 0x30.
__attribute__((naked)) unsigned RecordSize_56e290() {
    // Preserve the original +8 probe, ECX transport, EDX and final ADD flags.
    // The ordinary arithmetic spelling drops the probe and uses EDX as scratch.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "call " NFS_ASM_CODE(6505328) "\n\t"  // 0x00634370
        "mov ecx, dword ptr [eax + 8]\n\t"
        "call " NFS_ASM_CODE(6458560) "\n\t"  // 0x00628CC0
        "imul eax, eax, 0x13\n\t"
        "add eax, 4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x0056E380. Copy a name of up to 0x10 bytes into one of two fields, chosen by
// bit 6 of the session's flag word: +0xAC when it is set, +0x70 when it is not.
// A null name is copied nowhere.
void NFS_THISCALL StoreName_56e380(void* self, const char* name) {
    if (name == nullptr) {
        return;
    }
    const bool alternate = ((At<unsigned>(Session(), 0x12c) >> 6) & 1u) != 0;
    char* const slot =
        reinterpret_cast<char*>(self) + (alternate ? 0xacu : 0x70u);
    ::nfs::str::CopyN(slot, name, 0x10);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005699f0, nfs::frontend::NeedleAngle_5699f0);
NFS_DIAGNOSTIC_CODE(0x005699f0, nfs::frontend::NeedleAngle_5699f0);
NFS_BIND_CODE(0x00569a50, nfs::frontend::Infractions_RequestInfraction);
NFS_DIAGNOSTIC_CODE(0x00569a50, nfs::frontend::Infractions_RequestInfraction);
NFS_BIND_CODE(0x00569b60, nfs::frontend::ClearNamed_569b60);
NFS_DIAGNOSTIC_CODE(0x00569b60, nfs::frontend::ClearNamed_569b60);
NFS_BIND_CODE(0x00569b80, nfs::frontend::HandleFlag_569b80);
NFS_DIAGNOSTIC_CODE(0x00569b80, nfs::frontend::HandleFlag_569b80);
NFS_BIND_CODE(0x00569bb0, nfs::frontend::ScreenIsUp_569bb0);
NFS_DIAGNOSTIC_CODE(0x00569bb0, nfs::frontend::ScreenIsUp_569bb0);
NFS_BIND_CODE(0x00569ec0, nfs::frontend::ArmScreen_569ec0);
NFS_DIAGNOSTIC_CODE(0x00569ec0, nfs::frontend::ArmScreen_569ec0);
NFS_BIND_CODE(0x00569f20, nfs::frontend::DisarmScreen_569f20);
NFS_DIAGNOSTIC_CODE(0x00569f20, nfs::frontend::DisarmScreen_569f20);
NFS_BIND_CODE(0x00569fb0, nfs::frontend::SkinRow_569fb0);
NFS_DIAGNOSTIC_CODE(0x00569fb0, nfs::frontend::SkinRow_569fb0);
NFS_BIND_CODE(0x0056a3c0, nfs::frontend::CurrentRecord_56a3c0);
NFS_DIAGNOSTIC_CODE(0x0056a3c0, nfs::frontend::CurrentRecord_56a3c0);
NFS_BIND_CODE(0x0056a3e0, nfs::frontend::FilterMessage_56a3e0);
NFS_DIAGNOSTIC_CODE(0x0056a3e0, nfs::frontend::FilterMessage_56a3e0);
NFS_BIND_CODE(0x0056aec0, nfs::frontend::RaiseNodeBit_56aec0);
NFS_DIAGNOSTIC_CODE(0x0056aec0, nfs::frontend::RaiseNodeBit_56aec0);
NFS_BIND_CODE(0x0056af70, nfs::frontend::EnterOnce_56af70);
NFS_DIAGNOSTIC_CODE(0x0056af70, nfs::frontend::EnterOnce_56af70);
NFS_BIND_CODE(0x0056b0f0, nfs::frontend::Announce_56b0f0);
NFS_DIAGNOSTIC_CODE(0x0056b0f0, nfs::frontend::Announce_56b0f0);
NFS_BIND_CODE(0x0056b110, nfs::frontend::AnnounceAndDrop_56b110);
NFS_DIAGNOSTIC_CODE(0x0056b110, nfs::frontend::AnnounceAndDrop_56b110);
NFS_BIND_CODE(0x0056b140, nfs::frontend::AnnounceSlot_56b140);
NFS_DIAGNOSTIC_CODE(0x0056b140, nfs::frontend::AnnounceSlot_56b140);
NFS_BIND_CODE(0x0056b160, nfs::frontend::AnnounceOther_56b160);
NFS_DIAGNOSTIC_CODE(0x0056b160, nfs::frontend::AnnounceOther_56b160);
NFS_BIND_CODE(0x0056b400, nfs::frontend::PostAccept_56b400);
NFS_DIAGNOSTIC_CODE(0x0056b400, nfs::frontend::PostAccept_56b400);
NFS_BIND_CODE(0x0056b430, nfs::frontend::PostDecline_56b430);
NFS_DIAGNOSTIC_CODE(0x0056b430, nfs::frontend::PostDecline_56b430);
NFS_BIND_CODE(0x0056b770, nfs::frontend::RememberName_56b770);
NFS_DIAGNOSTIC_CODE(0x0056b770, nfs::frontend::RememberName_56b770);
NFS_BIND_CODE(0x0056b790, nfs::frontend::ClearNamed_56b790);
NFS_DIAGNOSTIC_CODE(0x0056b790, nfs::frontend::ClearNamed_56b790);
NFS_BIND_CODE(0x0056bc00, nfs::frontend::HasString_56bc00);
NFS_DIAGNOSTIC_CODE(0x0056bc00, nfs::frontend::HasString_56bc00);
NFS_BIND_CODE(0x0056bc30, nfs::frontend::CopyString_56bc30);
NFS_DIAGNOSTIC_CODE(0x0056bc30, nfs::frontend::CopyString_56bc30);
NFS_BIND_CODE(0x0056bc80, nfs::frontend::FormatNumber_56bc80);
NFS_DIAGNOSTIC_CODE(0x0056bc80, nfs::frontend::FormatNumber_56bc80);
NFS_BIND_CODE(0x0056bcd0, nfs::frontend::OrdinalString_56bcd0);
NFS_DIAGNOSTIC_CODE(0x0056bcd0, nfs::frontend::OrdinalString_56bcd0);
NFS_BIND_CODE(0x0056c060, nfs::frontend::PlaceGlyph_56c060);
NFS_DIAGNOSTIC_CODE(0x0056c060, nfs::frontend::PlaceGlyph_56c060);
NFS_BIND_CODE(0x0056c660, nfs::frontend::FilterValue_56c660);
NFS_DIAGNOSTIC_CODE(0x0056c660, nfs::frontend::FilterValue_56c660);
NFS_BIND_CODE(0x0056c740, nfs::frontend::VFormat_56c740);
NFS_DIAGNOSTIC_CODE(0x0056c740, nfs::frontend::VFormat_56c740);
NFS_BIND_CODE(0x0056c910, nfs::frontend::QuitKey_56c910);
NFS_DIAGNOSTIC_CODE(0x0056c910, nfs::frontend::QuitKey_56c910);
NFS_BIND_CODE(0x0056d170, nfs::frontend::BindRef_56d170);
NFS_DIAGNOSTIC_CODE(0x0056d170, nfs::frontend::BindRef_56d170);
NFS_BIND_CODE(0x0056d900, nfs::frontend::FillBlock_56d900);
NFS_DIAGNOSTIC_CODE(0x0056d900, nfs::frontend::FillBlock_56d900);
NFS_BIND_CODE(0x0056d980, nfs::frontend::CheckBlock_56d980);
NFS_DIAGNOSTIC_CODE(0x0056d980, nfs::frontend::CheckBlock_56d980);
NFS_BIND_CODE(0x0056d9b0, nfs::frontend::CtorRange_56d9b0);
NFS_DIAGNOSTIC_CODE(0x0056d9b0, nfs::frontend::CtorRange_56d9b0);
// src/game/frontend/screens/screens.cpp reaches this function by address; with the hook in place
// that call site names the code that lives there -- `CodeAt`.
NFS_BIND_CODE(0x0056dc00, nfs::frontend::VersionMatches_56dc00);
NFS_DIAGNOSTIC_CODE(0x0056dc00, nfs::frontend::VersionMatches_56dc00);
NFS_BIND_CODE(0x0056dcb0, nfs::frontend::RollOpponent_56dcb0);
NFS_DIAGNOSTIC_CODE(0x0056dcb0, nfs::frontend::RollOpponent_56dcb0);
NFS_BIND_CODE(0x0056ddd0, nfs::frontend::RecordState_56ddd0);
NFS_DIAGNOSTIC_CODE(0x0056ddd0, nfs::frontend::RecordState_56ddd0);
NFS_BIND_CODE(0x0056e100, nfs::frontend::cFrontendDatabase_GetSafehouseIconHash);
NFS_DIAGNOSTIC_CODE(0x0056e100, nfs::frontend::cFrontendDatabase_GetSafehouseIconHash);
NFS_BIND_CODE(0x0056e290, nfs::frontend::RecordSize_56e290);
NFS_DIAGNOSTIC_CODE(0x0056e290, nfs::frontend::RecordSize_56e290);
NFS_BIND_CODE(0x0056e380, nfs::frontend::StoreName_56e380);
NFS_DIAGNOSTIC_CODE(0x0056e380, nfs::frontend::StoreName_56e380);
