#include "core/original_data/shared/shared_float_operands.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/streaming/track_streamer_memory_queries.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/save/storage_interface.h"
#include "game/frontend/engine/fengine.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);
void* NFS_THISCALL FindByName_5b5b70(void* self, const char* name);
}  // namespace nfs::frontend



// One run of short functions from 0x00516980 to 0x00519450: the front end's
// own housekeeping. What holds them together is the shape rather than a
// subsystem -- each one reads a field or one of the four globals the run keeps
// coming back to (0x0091CADC, 0x0091CB20, 0x0091CF90, 0x009AB208), decides
// something small, and either answers with it or hands it to somebody else.
//
// Three things recur often enough to be named once here.
//
// The chain walk. The registry behind 0x0091CADC keeps a list of listeners at
// [[registry] + 0xD8] + 0x08, linked through +0x04, and a broadcast is one
// call to 0x005B7780 per link. The originals spell it out inline every time;
// Broadcast below is that loop, and 0x00518570, 0x00518DF0 and 0x00519150 all
// go through it. The `+ 0xD8` is tested against zero the way the originals
// test it -- as an integer, because a null base plus 0xD8 is not null and the
// `add`/`je` pair the compiler emitted only ever fires on -0xD8.
//
// The named notify. 0x00516BE0 does the same walk after looking a name up,
// and it is reached here by address on purpose: src/game/frontend/screens/screens.cpp
// leaves it unhooked because two other files call it through OriginalAt, so
// the address still reaches the game's own code.
//
// Where the far side is already ours it is called by name and the declaration
// below is the definition's, word for word -- a convention that drifts apart
// between the two links compiles and links in silence.

namespace nfs::str {
unsigned Length(const char* text);
char* Copy(char* dst, const char* src);
char* FindChar(char* text, int ch);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory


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

// 0x00516BE0 -- registry in ecx, then a message word, the name to look the
// listener up by, and the two numbers that ride along. Four stack arguments,
// removed by the callee.


// 0x00598A60 -- the log line: two strings, a level, and three hash words. It
// is variadic behind the six, and every caller in this run passes the empty
// string at 0x00890978 for the text, so nothing is ever read past them.
using LogFn = void(const char*, const char*, int, unsigned, unsigned, unsigned);

// 0x0045CE40 -- the tick counter, and 0x00462430 -- one reading turned into
// the seconds since it, as a float.
unsigned ReadTicks() { return ::nfs::CodeAt<unsigned()>(0x0045ce40u)(); }
float SecondsSince(unsigned when) {
    // 0x00462430 is ours -- frontend/elapsedreading.cpp. The type is
    // `long double` and not `float` for the same reason the replacement
    // is: the original ends on `fmulp`, so the answer sits in st(0) at
    // full width and a narrow declaration would round it here.
    return static_cast<float>(
        ::nfs::Named<long double(unsigned)>(&::nfs::frontend::SecondsSinceReading)(when));
}

// The empty string the originals hand to the log and answer with when they
// have nothing to name.
const char* const kEmpty = reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel));

// The listener chain of the registry behind 0x0091CADC, one call to
// 0x005B7780 per link. The registry pointer is re-read out of the object on
// every link because the original re-reads it -- the call is free to move it.
void Broadcast(unsigned message, int fourth) {
    void* const owner = NFS_OBJ(publishedFrontendController);
    const unsigned chain = At<unsigned>(owner, 0x0) + 0xd8u;
    if (chain == 0) {
        return;
    }
    void* node = At<void*>(reinterpret_cast<void*>(chain), 0x8);
    while (node != nullptr) {
        static_cast<::nfs::frontend::FEngine*>(At<void*>(owner, 0x0))->QueueMessage(
            reinterpret_cast<void*>(message), nullptr, node,
            reinterpret_cast<void*>(static_cast<unsigned>(fourth)), nullptr);
        node = At<void*>(node, 0x4);
    }
}

// The scan both wide-string walkers below are built out of: step by two bytes
// until the pair reads zero, and answer with where that happened. Neither
// caller does anything with what it walked past.
const unsigned short* ScanWide(const unsigned short* text) {
    const unsigned short* p = text;
    while (*p != 0) {
        ++p;
    }
    return p;
}

}  // namespace

// -- The registry behind 0x0091CADC, read four different ways. --

// The byte at +0x524C of whatever the registry points at, or zero when it
// points nowhere. The caller tests al, so the answer is a byte and not a
// truth value: the original hands the byte over as it found it.
unsigned char NFS_THISCALL Flag_516980(void* self) {
    void* const owner = At<void*>(self, 0x0);
    if (owner == nullptr) {
        return 0;
    }
    return At<unsigned char>(owner, 0x524c);
}

// The head of the listener chain, or zero when there is no chain.
unsigned NFS_THISCALL ChainHead_516ac0(void* self) {
    const unsigned chain = At<unsigned>(self, 0x0) + 0xd8u;
    if (chain == 0) {
        return 0;
    }
    return Global<unsigned>(chain + 0x8);
}

// The lookup at 0x005B5B70 against the same chain. The original reaches it by
// a tail jump, which is this call and this `ret 0x4` written shorter.
void* NFS_THISCALL Lookup_516ad0(void* self, const char* name) {
    return ::nfs::Named<void* NFS_THISCALL(void*, const char*)>(&::nfs::frontend::FindByName_5b5b70)(
        reinterpret_cast<void*>(At<unsigned>(self, 0x0) + 0xd8u), name);
}

// One named message with the number the caller keeps at +0x10 for a name.
void NFS_THISCALL UIMemcardBase_Abort(void* self) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x8867412du,
        static_cast<const char*>(static_cast<::nfs::frontend::MemoryCardDialogScreen*>(self)->keyboard.base.packageName),
        -1, 0xff);
}

// -- Two switches over a small mode, each answering with a fixed string. --

// The platform's file, by the mode the object keeps at +0x18. The original
// jumps through a six-entry table it keeps at 0x00516E74, whose first slot is
// the default arm -- so mode zero answers like anything above five.
// -- The stack at 0x0091CAE8 and the two small tests beside it. --

// Push one word onto the stack at 0x0091CAE8, whose depth is 0x0091CAE4.
// There is no room check: the original writes the slot and raises the count.
void FEManager_RequestPauseSimulation(unsigned value) {
    const unsigned depth = ::nfs::frontend::ModalPackageDepthStorage();
    reinterpret_cast<unsigned*>(NFS_AT_INT(bss_0091CAE8))[depth] = value;
    ::nfs::frontend::ModalPackageDepthStorage() = depth + 1;
}

// True when any of the eight bytes from +0x02 is set. Written out rather than
// looped: the loop the original runs is eight iterations long and the answer
// is the same, and a loop here is one -O3 pass away from a runtime call.
// Which of the two pads at +0x0C and +0x0D of the object behind 0x0091CF90 is
// the one asked about: zero for the first, one for the second, -1 for
// neither. A pad recorded as -1 is no pad and never matches, not even a
// caller asking about -1.
int WhichPad_517030(int pad) {
    void* const state = NFS_OBJ(bss_0091CF90, .field_00);
    const int first = At<signed char>(state, 0xc);
    if (first != -1 && first == pad) {
        return 0;
    }
    const int second = At<signed char>(state, 0xd);
    if (second != -1 && second == pad) {
        return 1;
    }
    return -1;
}

// -- Two ways of letting a block go. --
//
// While 0x009AB208 is up the block may belong to the pool at 0x009AA9D0, and
// a block inside that pool's window goes back to it rather than to the heap.
// A null block takes the pool path as well: the original tests it only to
// skip the window question, not to skip the call.

// The vtable form: two stack arguments, of which the second is not looked at.
void NFS_THISCALL ShapeMemoryAllocator_Free(void* self, void* block, unsigned unused) {
    (void)self;
    (void)unused;
    if (Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838)) != 0 &&
        (block == nullptr ||
         world::TrackUserMemoryContains(&::nfs::world::TrackStreamer::Current(),
                                      reinterpret_cast<unsigned>(block)) != 0)) {
        ::nfs::world::ReleaseTrackUserMemory(
            &::nfs::world::TrackStreamer::Current(), block);
        return;
    }
    memory::HeapFree(block);
}

// The plain form, whose address the game also parks in 0x00909E58 as the
// deleter to call.
void RCMP_PlayerFree(void* block) {
    if (Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838)) != 0 &&
        (block == nullptr ||
         world::TrackUserMemoryContains(&::nfs::world::TrackStreamer::Current(),
                                      reinterpret_cast<unsigned>(block)) != 0)) {
        ::nfs::world::ReleaseTrackUserMemory(
            &::nfs::world::TrackStreamer::Current(), block);
        return;
    }
    memory::HeapFree(block);
}

// -- The stopwatch at +0x11C..+0x13C, cleared two ways and stepped once. --

// The clear that leaves the two words above it alone.
void NFS_THISCALL ResetClock_5175d0(void* self) {
    At<unsigned>(self, 0x124) = 0;
    At<unsigned char>(self, 0x128) = 1;
    At<unsigned char>(self, 0x129) = 0;
    At<unsigned>(self, 0x12c) = 0;
    At<unsigned>(self, 0x130) = 0;
    At<unsigned>(self, 0x134) = 0;
    At<unsigned>(self, 0x138) = 0;
    At<unsigned>(self, 0x13c) = 0;
}

// The clear that sets them too.
void NFS_THISCALL InitClock_517610(void* self) {
    At<unsigned>(self, 0x11c) = 1;
    At<unsigned>(self, 0x120) = 1;
    At<unsigned>(self, 0x124) = 0;
    At<unsigned char>(self, 0x128) = 1;
    At<unsigned char>(self, 0x129) = 0;
    At<unsigned>(self, 0x12c) = 0;
    At<unsigned>(self, 0x130) = 0;
    At<unsigned>(self, 0x134) = 0;
    At<unsigned>(self, 0x138) = 0;
    At<unsigned>(self, 0x13c) = 0;
}

// One step of the same stopwatch.
//
// Held (+0x129) means the elapsed float is frozen: the accumulator at +0x138
// is copied into +0x13C and nothing moves. Otherwise the first step after a
// reset (+0x128) takes a fresh reading, and then the seconds since the last
// reading are added to what +0x13C carried.
//
// The sum stays in the register at the coprocessor's own width and is written
// to +0x138 as a four-byte float on the way past, which is the only rounding
// -- so the comparison against the second at 0x0089165C is made against the
// wide value and not the stored one. Hence `long double`, the type that names
// that register here. The original branches on `fnstsw`/`test ah,0x41`, which
// leaves only "greater" going forward; `> ` says the same thing, unordered
// included.
//
// Past a second the tenths reset, the counter at +0x130 steps, and on its
// sixtieth it rolls into +0x134 -- and the clock is re-read, so the second
// that has just been counted is not counted again.
void NFS_THISCALL StepClock_517920(void* self) {
    if (At<unsigned char>(self, 0x129) != 0) {
        At<unsigned>(self, 0x13c) = At<unsigned>(self, 0x138);
        return;
    }
    if (At<unsigned char>(self, 0x128) != 0) {
        At<unsigned char>(self, 0x128) = 0;
        At<unsigned>(self, 0x124) = ReadTicks();
    }
    At<float>(self, 0x138) = SecondsSince(At<unsigned>(self, 0x124));

    const unsigned now = ReadTicks();
    const long double sum = static_cast<long double>(At<float>(self, 0x13c)) +
                            static_cast<long double>(At<float>(self, 0x138));
    At<unsigned>(self, 0x124) = now;
    At<float>(self, 0x138) = static_cast<float>(sum);
    if (!(sum > NFS_OBJ(sharedFloat999))) {
        return;
    }

    const int stepped = At<int>(self, 0x130) + 1;
    At<unsigned>(self, 0x13c) = 0;
    At<int>(self, 0x130) = stepped;
    if (stepped > 0x3b) {
        const int rolled = At<int>(self, 0x134) + 1;
        At<int>(self, 0x130) = 0;
        At<int>(self, 0x134) = rolled;
    }
    At<unsigned>(self, 0x124) = ReadTicks();
}

// -- Three plain constructors. --

// The words at +0x02 and +0x06 are written last and unaligned, which is how
// the original leaves the ten bytes from the start clear without a fill.
void* NFS_THISCALL Construct_516d40(void* self) {
    At<unsigned char>(self, 0x0) = 0;
    At<unsigned char>(self, 0x1) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0xff;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned char>(self, 0x24) = 1;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned char>(self, 0x2c) = 0;
    At<unsigned>(self, 0x2) = 0;
    At<unsigned>(self, 0x6) = 0;
    return self;
}


// A field of its own and nothing more: the original compares the address it
// is about to answer with against the empty string and answers with the empty
// string when they are equal, which is the same address either way.
void* NFS_THISCALL FieldAt18_5176c0(void* self) {
    return static_cast<unsigned char*>(self) + 0x18;
}

// True while the object behind 0x0091CB10 is in one of the three states its
// word at +0x11C can hold that count as running. No object is not running.
int IsRunning_517a20() {
    void* const state = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (state == nullptr) {
        return 0;
    }
    const unsigned which = At<unsigned>(state, 0x11c);
    if (which == 3 || which == 4 || which == 5) {
        return 1;
    }
    return 0;
}

// -- Two readings of a fixed-length name. --

// The eighth character read as a hexadecimal digit, upper case only, and zero
// for anything else. The two tests are not an if/else: a character that is a
// digit fails the second pair and keeps the value the first pair gave it.
// Both comparisons are signed, so a byte above 0x7F is neither.
int HexDigitAt7_518150(const char* name) {
    const signed char c = static_cast<signed char>(name[7]);
    int value = 0;
    if (c >= '0' && c <= '9') {
        value = c - '0';
    }
    if (c >= 'A' && c <= 'Z') {
        value = c - 0x37;
    }
    return value;
}

// The length of the same name once the underscores padding it out to seven
// characters are dropped. The walk starts below the seventh character and
// stops on the first that is not an underscore, so a name that is not padded
// answers with seven and one that is entirely underscores walks off the front
// -- as the original does.
int TrimmedLength_518180(const char* name) {
    const char* p = name + 6;
    if (*p == '_') {
        do {
            --p;
        } while (*p == '_');
    }
    return static_cast<int>(p - name) + 1;
}

// -- Three broadcasts. --

// The one that decides which of two messages a state change is worth saying.
// Leaving state three for one, two or four is either silent or the one
// message of its own; everything else that is not a move to nothing says the
// other. A move to nothing says nothing at all.
void NFS_THISCALL PublishStateChange_519150(void* self, unsigned from,
                                            unsigned to) {
    (void)self;
    if (from == 3) {
        if (to == 1 || to == 4) {
            return;
        }
        if (to == 2) {
            Broadcast(0x3a2be557u, -1);
            return;
        }
    }
    if (to == 0) {
        return;
    }
    Broadcast(0x8867412du, -1);
}

// -- The date line at 0x0091CC5C. --
//
// The original does the whole calendar: it divides the argument down to days,
// splits off the years at 365.25 apiece, walks a month table it builds on the
// stack and corrects February on the leap years. Not one of those numbers
// reaches memory. The only writes it makes outside its own frame are the two
// copies of the fixed string at 0x0089B7A8 -- "2000/1/1 00:00:00" -- into the
// buffer at 0x0091CC5C, one on each way out, and the answer is that buffer.
// So the calendar is dead code MSVC kept and the line is a stub; what is
// written here is what the function does, not what it was meant to do.
//
// The two copies write the same bytes, so doing it once covers both exits.
char* FormatTime_518e80(unsigned when) {
    (void)when;
    return str::Copy(&NFS_OBJ(bss_0091CC5C, .text[0]),
                     reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B7A0, 0x8)));
}

// -- Two walks over wide strings that keep nothing. --
//
// Both read to the end of every string they are given and answer with where
// the last one ended; nothing else comes of them. They look like what is left
// of a length count whose result stopped being used.

const unsigned short* ScanOne_519370(const unsigned short* text) {
    return ScanWide(text);
}

const unsigned short* ScanMany_519390(const unsigned short* text,
                                      unsigned count,
                                      const unsigned short* const* list) {
    const unsigned short* end = ScanWide(text);
    for (unsigned i = 0; i < count; ++i) {
        end = ScanWide(list[i]);
    }
    return end;
}

// -- Two remaining tests. --

// A name is usable when it is shorter than eight characters and holds no
// space. The original writes the second half as `neg`/`sbb`/`inc`, which is
// "the search came back empty" and nothing more.
bool NFS_STDCALL NameIsPlain_519420(char* name) {
    if (static_cast<int>(str::Length(name)) >= 8) {
        return false;
    }
    return str::FindChar(name, ' ') == nullptr;
}

// The answer to give for a message word: normally the caller's own, but two
// particular words are refused with -1 while the byte at +0x77 is down.
int NFS_THISCALL PickAnswer_519450(void* self, unsigned message,
                                   int otherwise) {
    auto* const obj = static_cast<MemoryCardDialogScreen*>(self);
    if (obj->groupActive == 0 &&
        (message == 0x48122792u || message == 0x4ac5e165u)) {
        return -1;
    }
    return otherwise;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00516980, nfs::frontend::Flag_516980);
NFS_DIAGNOSTIC_CODE(0x00516980, nfs::frontend::Flag_516980);
NFS_BIND_CODE(0x00516ac0, nfs::frontend::ChainHead_516ac0);
NFS_DIAGNOSTIC_CODE(0x00516ac0, nfs::frontend::ChainHead_516ac0);
NFS_BIND_CODE(0x00516ad0, nfs::frontend::Lookup_516ad0);
NFS_DIAGNOSTIC_CODE(0x00516ad0, nfs::frontend::Lookup_516ad0);
NFS_BIND_CODE(0x00516d40, nfs::frontend::Construct_516d40);
NFS_DIAGNOSTIC_CODE(0x00516d40, nfs::frontend::Construct_516d40);
NFS_BIND_CODE(0x00516ee0, nfs::frontend::FEManager_RequestPauseSimulation);
NFS_DIAGNOSTIC_CODE(0x00516ee0, nfs::frontend::FEManager_RequestPauseSimulation);
NFS_BIND_CODE(0x00517030, nfs::frontend::WhichPad_517030);
NFS_DIAGNOSTIC_CODE(0x00517030, nfs::frontend::WhichPad_517030);
NFS_BIND_CODE(0x00517400, nfs::frontend::ShapeMemoryAllocator_Free);
NFS_DIAGNOSTIC_CODE(0x00517400, nfs::frontend::ShapeMemoryAllocator_Free);
NFS_BIND_CODE(0x005174e0, nfs::frontend::RCMP_PlayerFree);
NFS_DIAGNOSTIC_CODE(0x005174e0, nfs::frontend::RCMP_PlayerFree);
NFS_BIND_CODE(0x005175d0, nfs::frontend::ResetClock_5175d0);
NFS_DIAGNOSTIC_CODE(0x005175d0, nfs::frontend::ResetClock_5175d0);
NFS_BIND_CODE(0x00517610, nfs::frontend::InitClock_517610);
NFS_DIAGNOSTIC_CODE(0x00517610, nfs::frontend::InitClock_517610);
NFS_BIND_CODE(0x005176c0, nfs::frontend::FieldAt18_5176c0);
NFS_DIAGNOSTIC_CODE(0x005176c0, nfs::frontend::FieldAt18_5176c0);
NFS_BIND_CODE(0x00517920, nfs::frontend::StepClock_517920);
NFS_DIAGNOSTIC_CODE(0x00517920, nfs::frontend::StepClock_517920);
NFS_BIND_CODE(0x00517a20, nfs::frontend::IsRunning_517a20);
NFS_DIAGNOSTIC_CODE(0x00517a20, nfs::frontend::IsRunning_517a20);
NFS_BIND_CODE(0x00518150, nfs::frontend::HexDigitAt7_518150);
NFS_DIAGNOSTIC_CODE(0x00518150, nfs::frontend::HexDigitAt7_518150);
NFS_BIND_CODE(0x00518180, nfs::frontend::TrimmedLength_518180);
NFS_DIAGNOSTIC_CODE(0x00518180, nfs::frontend::TrimmedLength_518180);
NFS_BIND_CODE(0x00518e80, nfs::frontend::FormatTime_518e80);
NFS_DIAGNOSTIC_CODE(0x00518e80, nfs::frontend::FormatTime_518e80);
NFS_BIND_CODE(0x00519150, nfs::frontend::PublishStateChange_519150);
NFS_DIAGNOSTIC_CODE(0x00519150, nfs::frontend::PublishStateChange_519150);
NFS_BIND_CODE(0x00519370, nfs::frontend::ScanOne_519370);
NFS_DIAGNOSTIC_CODE(0x00519370, nfs::frontend::ScanOne_519370);
NFS_BIND_CODE(0x00519390, nfs::frontend::ScanMany_519390);
NFS_DIAGNOSTIC_CODE(0x00519390, nfs::frontend::ScanMany_519390);
NFS_BIND_CODE(0x00519400, nfs::frontend::UIMemcardBase_Abort);
NFS_DIAGNOSTIC_CODE(0x00519400, nfs::frontend::UIMemcardBase_Abort);
NFS_BIND_CODE(0x00519420, nfs::frontend::NameIsPlain_519420);
NFS_DIAGNOSTIC_CODE(0x00519420, nfs::frontend::NameIsPlain_519420);
NFS_BIND_CODE(0x00519450, nfs::frontend::PickAnswer_519450);
NFS_DIAGNOSTIC_CODE(0x00519450, nfs::frontend::PickAnswer_519450);
