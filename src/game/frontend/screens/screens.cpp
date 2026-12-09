#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/frontend/screens/tutorial_movie_names.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "game/input/bindings/cursor_state.h"
#include "game/world/roads/trackstreamer.h"
#include "game/input/replay/session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/runtime/frame_time.h"
#include "game/video/playback/av_player.h"
#include "game/video/playback/movie_texture.h"
#include "game/frontend/save/memory_card_imp.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/storage/shape_memory_allocator.h"
#include "game/egami/shape_memory.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/text/game_language.h"
#include "game/memory/runtime_memory.h"
#include "game/save/storage_interface.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/legacy/subtitler.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);
void NFS_THISCALL FEngine_Render(void* self);
void* NFS_THISCALL PopSlot_5b0d20(void* self);
}  // namespace nfs::frontend
namespace nfs::net {
void* Entry_7f0f48(void* header, int number);
void* NFS_THISCALL Construct_7f40ce(void* self);
}  // namespace nfs::net
namespace nfs::time {
long double TickerDifference_45ce70(unsigned start, unsigned end);
}  // namespace nfs::time



// One run of short functions from 0x005169D0 to 0x005188B0, each of which
// does its own small piece of work and then makes one or two plain calls
// outward. They are not a subsystem: what holds them together is the shape.
// Everything here reads a field or a global, decides something, and hands the
// result to somebody else -- no allocation of its own except the two sizing
// wrappers at 0x00517330 and 0x00517470, which pass the block straight back
// to the caller.
//
// Where the far side is already ours it is called by name, and the
// declaration below is the definition's, word for word: a convention that
// drifts apart between the two links silently and takes the caller's frame
// with it. Where the far side is still the game's, the address is used.
//
// Two hops deserve naming.
//
// 0x00518070 calls 0x00652B00, which is nothing but `jmp 0x007C7250`. That
// relay reaches the runtime heap release, so the far end is used directly.
//
// 0x00517520 publishes the installed shape allocator through 0x007E9410.

namespace nfs::str {
int CompareNoCaseN(const char* first, const char* second, int limit);
unsigned Length(const char* text);
char* CopyN(char* dst, const char* src, unsigned count);
int Compare(const char* left, const char* right);
}  // namespace nfs::str

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory

namespace nfs::attrib {
}  // namespace nfs::attrib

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

// 0x005C53C0 -- reached three times from the first three bodies below, always
// through the pointer the object keeps at +0x00 and always with two stack
// arguments it removes itself.
using PostFn = void* NFS_THISCALL(void*, int, int);

// 0x00660270 -- value, width in bits, channel; the answer replaces the value.
using BitsFn = unsigned(unsigned, unsigned, unsigned);

using RelayOneFn = void NFS_THISCALL(void*, int);

// 0x0045CE40 -- the tick counter, and 0x0045CE70 -- the difference between two
// of its readings. The latter ends `fmul DWORD PTR ds:0x90dd40; ret`, so its
// answer stays in st(0) at the coprocessor's own width; none of the sixteen
// call sites in the image spills it to four bytes before using it. Declared
// `float` the call would round where the original does not.
unsigned ReadTicks() { return ::nfs::CodeAt<unsigned()>(0x0045ce40u)(); }
long double TicksBetween(unsigned from, unsigned to) {
    return ::nfs::Named<long double(unsigned, unsigned)>(&::nfs::time::TickerDifference_45ce70)(from, to);
}

}  // namespace

// -- Three that hand a number to 0x005C53C0 through the object at +0x00. --

// The flag is one only when the mode word is exactly six AND the float at
// 0x00925970 is above zero; the original spells the second half as a compare
// against the zero constant at 0x00890968 rather than against an immediate.
// The number beside it is the scaled global truncated toward zero, which the
// original reaches by calling the CRT's _ftol at 0x007C4B80.
void* NFS_THISCALL PostScaled_5169d0(void* self) {
    int flag = 0;
    if (NFS_OBJ(publishedGameFlow, .state) == 6 &&
        NFS_OBJ(bss_00925970) > NFS_OBJ(sharedFloatZero)) {
        flag = 1;
    }
    const int scaled = static_cast<int>(NFS_OBJ(bss_009259BC) *
                                        NFS_OBJ(sharedFloat1200));
    return ::nfs::CodeAt<PostFn>(0x005c53c0u)(At<void*>(self, 0x0), scaled, flag);
}

// The same call with both numbers zero.
void* NFS_THISCALL PostZero_516a20(void* self) {
    return ::nfs::CodeAt<PostFn>(0x005c53c0u)(At<void*>(self, 0x0), 0, 0);
}

// Take one slot from the object at +0x00, hand it straight back to a second
// entry point of the same object, and answer with the slot. The original
// re-reads +0x00 for the second call rather than keeping it, and that is
// written out as it stands.
void* NFS_THISCALL TakeThenRelease_516a70(void* self) {
    void* const slot = ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::frontend::PopSlot_5b0d20)(
        At<void*>(self, 0x0));
    ::nfs::CodeAt<unsigned char NFS_THISCALL(void*, void*)>(0x005b7bb0u)(
        At<void*>(self, 0x0), slot);
    return slot;
}

// -- The 0x00516BE0 family: a name, a node list and one call outward. --

// The registry the object at +0x00 carries is a sub-object at its +0xD8, and
// the original tests the ADDRESS of that sub-object against null -- `add
// eax,0xd8` followed by `je`, which is what MSVC 7.1 makes of `&owner->reg ==
// 0`. It is not a test of the owner, and it is transcribed as the address
// test it is: unsigned arithmetic, so that nothing is entitled to fold it.
//
// Answers whether the first node in the registry that carries something at
// +0x20 is named by the argument. An empty registry and a name that is not
// there are the same `ret`.
unsigned char NFS_THISCALL NameMatches_516b90(void* self, const char* name) {
    const unsigned registry = At<unsigned>(self, 0x0) + 0xd8u;
    if (registry == 0) {
        return 0;
    }
    void* node = At<void*>(reinterpret_cast<void*>(registry), 0xc);
    if (node == nullptr) {
        return 0;
    }
    while (At<void*>(node, 0x20) == nullptr) {
        node = At<void*>(node, 0x8);
        if (node == nullptr) {
            return 0;
        }
    }
    return str::Compare(name, At<const char*>(node, 0xc)) == 0 ? 1 : 0;
}

void* NFS_THISCALL Emit_516be0(void* self, void* first, const char* name,
                               int third, int fifth) {
    return reinterpret_cast<void*>(ScreenEventQueue::QueueForName(
        static_cast<ScreenPackageStack*>(self), first, name, third, fifth));
}

void* NFS_THISCALL PostScreenEvent(void* dispatcher, void* payload, const char* name,
                                  int status) {
    return reinterpret_cast<void*>(ScreenEventQueue::QueueForName(
        static_cast<ScreenPackageStack*>(dispatcher), payload, name, -1, status));
}

void* NFS_THISCALL Emit_516c70(void* self, void* first, void* node) {
    return reinterpret_cast<void*>(ScreenEventQueue::QueueForPackage(
        static_cast<ScreenPackageStack*>(self), first, static_cast<FEPackage*>(node), -1, 0));
}

void* NFS_THISCALL Emit_516c90(void* self, void* first, const char* name, int third) {
    return reinterpret_cast<void*>(ScreenEventQueue::QueueWithDefaultCommand(
        static_cast<ScreenPackageStack*>(self), first, name, third));
}

void* NFS_THISCALL Emit_516cc0(void* self, void* first, const char* name) {
    auto* const stack = static_cast<ScreenPackageStack*>(self);
    auto* const package = ScreenPackageStack::FindPackage(stack, name);
    if (package == nullptr) return nullptr;
    return reinterpret_cast<void*>(ScreenEventQueue::QueueForPackage(stack, first, package, -5, 0));
}

// -- Loose ends around globals. --

// Gated on 0x008F374C: step the object two pointers deep from 0x0091CADC, and
// then hand the pair of globals at 0x00987F54 and 0x00987F58 to 0x0056FDB0 in
// that order.
void Sync_516f70() {
    if (NFS_OBJ(data_008F374C) == 0) {
        return;
    }
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::FEngine_Render)(
        At<void*>(NFS_OBJ(publishedFrontendController), 0x0));
    ::nfs::CodeAt<void(void*, void*)>(0x0056fdb0u)(
        reinterpret_cast<void*>(static_cast<unsigned>(input::CursorState::Global().x)),
        reinterpret_cast<void*>(static_cast<unsigned>(input::CursorState::Global().y)));
}

// Sixty-four bytes of the argument into the buffer at 0x008F37D0, and a byte
// beside it says the buffer has been written. CopyN does not terminate a
// truncated result, which is the original's behaviour and not an oversight.
char* Store_517290(const char* text) {
    Global<unsigned char>(NFS_AT(bss_0091CB0C)) = 1;
    return str::CopyN(reinterpret_cast<char*>(NFS_AT_INT(data_008F37D0)), text, 0x40);
}

// Whether the interval measured from the tick in 0x008F3814 has passed five
// thousand. The original branches on `test ah,0x41` after `fcomp`, which is
// true for less-than, equal and unordered alike -- so the answer is one only
// on a strict greater-than.
//
// The comparison is made on the wide answer: `call 0x462430` is followed
// straight by `fcomp DWORD PTR ds:0x89b5e4` at 0x005172CB, with no store to
// four bytes in between. Rounding it first would move the border by half an
// ulp of the five thousand.
int ElapsedOver_5172c0() {
    const long double elapsed = ::nfs::Named<long double(unsigned)>(&::nfs::frontend::SecondsSinceReading)(Global<unsigned>(NFS_AT(data_008F3814)));
    return elapsed > NFS_OBJ(rdata_0089B5E4, .field_00) ? 1 : 0;
}

// -- The two allocation wrappers. --

// Walks a chain of descriptors and folds each one into the flag word that
// goes to the heap; the chain steps through +0x08 and each descriptor's kind
// is at +0x00, its number at +0x04. The original reaches the four kinds
// through a jump table at 0x005173B0 whose first entry -- kind 1 -- is the
// chain step itself, so kind 1 contributes nothing.
//
// Kind 3 is the only one that survives the loop twice over: besides folding
// into the flags it stays in a register of its own and becomes the last
// argument of the named allocator on the other branch.
void* NFS_STDCALL AllocateShaped_517330(unsigned size, void* descriptors) {
    unsigned flags = 0x40;
    unsigned tag = 0;
    for (void* node = descriptors; node != nullptr;
         node = At<void*>(node, 0x8)) {
        switch (At<unsigned>(node, 0x0)) {
            case 2:
                flags |= (At<unsigned>(node, 0x4) & 0x1ffcu) << 6;
                break;
            case 3:
                tag = At<unsigned>(node, 0x4);
                flags |= (tag & 0x1ffcu) << 0x11;
                break;
            case 4:
                flags &= ~0x40u;
                break;
            default:
                break;
        }
    }

    if (Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838)) == 0) {
        return memory::HeapAlloc(size, flags);
    }
    return ::nfs::world::AllocateTrackUserMemory(
        &::nfs::world::TrackStreamer::Current(), size,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B5FC)), tag);
}

// The same fork with the numbers spelled out by the caller instead of read
// from a chain. A missing or empty name becomes "RCMP_Mem"; the size is the
// two size arguments added together; and the flag word packs the second of
// them above the first, sets bit zero and shifts the lot up by six.
void* AllocateNamed_517470(const char* name, unsigned size, unsigned tag,
                           unsigned extra) {
    if (name == nullptr || *name == '\0') {
        name = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B61C));
    }
    const unsigned total = size + extra;

    if (Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838)) != 0) {
        return ::nfs::world::AllocateTrackUserMemory(
            &::nfs::world::TrackStreamer::Current(), total, name, extra);
    }

    unsigned packed = tag;
    if (packed == 0) {
        packed = 0x80;
    }
    unsigned flags = ((extra & 0x1ffcu) << 0xb) | (packed & 0x1ffcu);
    flags |= 1u;
    flags <<= 6;
    return memory::HeapAlloc(total, flags);
}

// The constructor of the object those two allocators belong to. Besides the
// fields it also publishes the pair of them, by address, into the two slots
// at 0x00909E54 and 0x00909E58, with the argument beside them, then installs
// the shared shape allocator.
void* NFS_THISCALL Construct_517520(void* self, void* owner) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x4) = 0xa0000;
    At<unsigned char>(self, 0x14) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned char>(self, 0x18) = 0;
    At<unsigned char>(self, 0x15) = Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 0 ? 1 : 0;
    At<unsigned char>(self, 0x16) = 0;
    At<unsigned char>(self, 0x17) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x118) = 0;
    At<unsigned>(self, 0x11c) = 3;
    At<unsigned>(self, 0x120) = 3;
    At<unsigned>(self, 0x140) = 0;
    At<unsigned>(self, 0x144) = 0;

    auto& hooks = ::nfs::video::MovieMemoryHookState();
    hooks.context = reinterpret_cast<unsigned>(owner);
    hooks.allocation = CodeAddress(0x00517470);
    hooks.release = CodeAddress(0x005174e0);
    egami::ShapeMemory::InstallAllocator(&ShapeMemoryAllocator::Shared());
    return self;
}

// -- Two that end in a tail jump onto a bound forwarder. --
//
// Both re-read the handle at +0x140 after the initial null check, and both
// leave the first reading in eax when the second comes back null. Written as
// two bodies rather than one template because the only thing that differs is
// which forwarder the tail jump goes to, and a function pointer carrying a
// calling convention is not something to put through a template parameter.

void* NFS_THISCALL PollThenBind_517660(void* self) {
    void* const handle = At<void* volatile>(self, 0x140);
    if (handle == nullptr) {
        return nullptr;
    }
    void* const again = At<void* volatile>(self, 0x140);
    if (again == nullptr) {
        return handle;
    }
    const int level = static_cast<video::AvPlayer*>(again)->SetLevel(0);
    return reinterpret_cast<void*>(static_cast<unsigned>(level));
}

void* NFS_THISCALL PollThenBind_517690(void* self) {
    void* const handle = At<void* volatile>(self, 0x140);
    if (handle == nullptr) {
        return nullptr;
    }
    void* const again = At<void* volatile>(self, 0x140);
    if (again == nullptr) {
        return handle;
    }
    const int level = static_cast<video::AvPlayer*>(again)->Unpause();
    return reinterpret_cast<void*>(static_cast<unsigned>(level));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CompareNoCaseNFn = decltype(::nfs::str::CompareNoCaseN);

// The table of thirty-eight movie names at 0x008F3818 against the string the
// object carries at +0x18, compared case-insensitively over the length of the
// table's name rather than of the whole string -- so a table entry matches
// any argument that starts with it.
//
// Three things about the loop are transcribed as they stand. It does not stop
// at the first match: a later entry overwrites the answer of an earlier one.
// The number is taken from the entry the moment the first compare succeeds,
// before the second condition is looked at, so it survives even when the
// second one then zeroes it. And the second compare is against the fixed
// "MOVIES\psa" rather than against the argument, which makes it a test of
// which entry we are on and not of what was asked for.
int NFS_THISCALL LookupMovieValue_5178b0(void* self) {
    using Entry = ::nfs::copy::Data_008F3814_Row;

    const char* const wanted =
        reinterpret_cast<const char*>(static_cast<unsigned char*>(self) + 0x18);
    int answer = 0x7f;
    using MovieTable = ::nfs::copy::Data_008F3814;
    const Entry* const first = ::nfs::OpaqueAt<const Entry>(
        NFS_AT_INT(data_008F3814, __builtin_offsetof(MovieTable, rows)));
    const Entry* const last = first + sizeof(MovieTable::rows) / sizeof(Entry);
    for (const Entry* entry = first; entry < last; ++entry) {
        const int length = static_cast<int>(str::Length(
            static_cast<const char*>(entry->string)));
        if (::nfs::Named<CompareNoCaseNFn>(
                &::nfs::str::CompareNoCaseN)(
                static_cast<const char*>(entry->string), wanted, length) != 0) {
            continue;
        }
        answer = static_cast<int>(entry->id);
        if (Global<unsigned char>(NFS_AT(bss_009260B8)) == 0) {
            continue;
        }
        const int again = static_cast<int>(str::Length(
            static_cast<const char*>(entry->string)));
        if (::nfs::Named<CompareNoCaseNFn>(
                &::nfs::str::CompareNoCaseN)(
                static_cast<const char*>(entry->string),
                reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089AA10)),
                again) != 0) {
            continue;
        }
        answer = 0;
    }
    return answer;
}

// Sixteen or twenty, depending on a global. The original writes the choice as
// `neg`/`sbb`/`and`/`add`, which is a branchless way of saying exactly this.
unsigned MoviePlayer_GetMillisecondsPerFrame() {
    return ::nfs::game::ReadVideoTimingMode() != 0 ? 0x10u : 0x14u;
}

// One fixed address when the field at +0x11C is five, and otherwise whatever
// 0x00503400 answers for the fixed triple (0, 1, 0).
void* NFS_THISCALL Pick_517a00(void* self) {
    if (At<unsigned>(self, 0x11c) == 5) {
        return &::nfs::video::MovieTexture::PlaybackRecord();
    }
    return ::nfs::CodeAt<void*(int, int, int)>(0x00503400u)(0, 1, 0);
}

// True on either of two unrelated grounds. The stack argument is never read;
// it is here because the original removes four bytes on the way out.
unsigned char NFS_THISCALL Ready_517a80(void* self, unsigned) {
    if (::nfs::text::GameLanguage::Current() != 0) {
        return 1;
    }
    return At<unsigned char>(self, 0x1c) != 0 ? 1 : 0;
}

// -- The little clock at +0x14 and +0x18. --

// Frozen while the byte at +0x1D is set: the tick is still taken and stored,
// so that the first unfrozen step measures from now and not from whenever the
// clock was stopped, but the accumulator is answered untouched.
//
// The answer is wide. The last instruction before `ret` is `fst DWORD PTR
// [esi+0x14]` at 0x00517AF9 -- a store without a pop, so the field takes the
// rounded four bytes while the sum itself goes back to the caller at the
// coprocessor's own width. The whole chain above it is wide too: `call
// 0x45ce70` leaves its answer in st(0), `fmul ds:0x890d60` and `fadd
// [esi+0x14]` both read four bytes and keep the running value where it is.
// The frozen branch is `fld DWORD PTR [esi+0x14]`, which is exact in either
// width.
long double NFS_THISCALL Advance_517ac0(void* self) {
    if (At<unsigned char>(self, 0x1d) != 0) {
        const unsigned now = ReadTicks();
        const long double held = At<float>(self, 0x14);
        At<unsigned>(self, 0x18) = now;
        return held;
    }

    const unsigned now = ReadTicks();
    const long double step =
        TicksBetween(At<unsigned>(self, 0x18), now) * NFS_OBJ(earlySharedFloat0p001);
    At<unsigned>(self, 0x18) = now;
    const long double total = step + At<float>(self, 0x14);
    At<float>(self, 0x14) = static_cast<float>(total);
    return total;
}

// The tick alone, without touching the accumulator.
void NFS_THISCALL Restart_517b00(void* self) {
    At<unsigned>(self, 0x18) = ReadTicks();
}

// The same for whichever object the global at 0x0091CB1C names, if any.
void RestartCurrent_517b10() {
    void* const current = NFS_OBJ(bss_0091CB1C);
    if (current == nullptr) {
        return;
    }
    At<unsigned>(current, 0x18) = ReadTicks();
}

// Whether the name is one of the five tutorial events. The original compares
// them in this order and stops at the first hit; the byte at +0x1C is written
// on both outcomes. Each Compare stops at the opposing literal NUL, so
// even an unterminated input is read for at most 19 bytes.
void NFS_THISCALL MarkTutorial_517b30(void* self, const char* name) {
    const bool tutorial =
        str::Compare(name, frontend::kTutorialMovieNames->drag) == 0 ||
        str::Compare(name, frontend::kTutorialMovieNames->speedtrap) == 0 ||
        str::Compare(name, frontend::kTutorialMovieNames->tollbooth) == 0 ||
        str::Compare(name, reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B018))) == 0 ||
        str::Compare(name, reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B028))) == 0;
    static_cast<SubTitler*>(self)->field_1c = tutorial ? 1 : 0;
}

// A list whose one node is the object's own tail. 0x007F3EEF clears the two
// words at +0x04 and +0x08; the count that goes into +0x04 straight
// afterwards overwrites the first of them, and that is the original's order,
// not a redundancy introduced here.
void* NFS_THISCALL Construct_517c30(void* self) {
    void* const inner = static_cast<unsigned char*>(self) + 0x4;
    ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::net::Construct_7f40ce)(inner);
    At<void*>(self, 0x0) = inner;
    At<unsigned>(self, 0x4) = 1;
    At<unsigned>(self, 0x8) = 0;
    return self;
}

// -- Four record readers, all through the bit reader on channel nine. --
//
// 0x00660270 takes a value and a width and answers with the value the stream
// held; a width of one is a flag, and the answer is folded back to zero or
// one rather than stored as it came. 0x00660320 takes a pointer instead and
// fills what it points at. Which of the two a field goes through, and how
// wide it is, is the whole content of these bodies.

void NFS_STDCALL ReadFlag_517da0(void* record) {
    const unsigned value = At<unsigned char>(record, 0x0);
    At<unsigned char>(record, 0x0) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(value, 1, 9) != 0 ? 1 : 0;
}

void NFS_THISCALL ReadRecord_517dc0(void* /*self*/, void* record) {
    At<unsigned>(record, 0x0) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(At<unsigned>(record, 0x0), 0x20, 9);
    At<unsigned>(record, 0x4) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(At<unsigned>(record, 0x4), 0x10, 9);
    At<unsigned>(record, 0x8) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(At<unsigned>(record, 0x8), 0x20, 9);
    At<unsigned>(record, 0xc) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(At<unsigned>(record, 0xc), 0x20, 9);
    At<unsigned>(record, 0x10) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(At<unsigned>(record, 0x10), 0x20, 9);
    At<unsigned char>(record, 0x14) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(At<unsigned char>(record, 0x14), 1, 9) !=
                0
            ? 1
            : 0;
    At<unsigned char>(record, 0x15) =
        ::nfs::CodeAt<BitsFn>(0x00660270u)(At<unsigned char>(record, 0x15), 1, 9) !=
                0
            ? 1
            : 0;
}

// The writing side, eight bits wide. The gated one drops the write entirely
// when the global says the stream is not open; the other never asks.
void NFS_STDCALL WriteGated_517e70(unsigned value) {
    if (::nfs::replay::CaptureStateWord() == 0) {
        return;
    }
    ::nfs::CodeAt<void(unsigned, unsigned, unsigned)>(0x00660200u)(value, 8, 9);
}

void Write_517f60(unsigned value) {
    ::nfs::CodeAt<void(unsigned, unsigned, unsigned)>(0x00660200u)(value, 8, 9);
}

// A title followed by a count and that many entries, each copied into its own
// 0x100-byte slot starting at +0x804 -- wide characters, which is why the
// copy is 0x00461180 and not one of the byte routines. The count is stored
// whether or not there is anything to copy, and both exits answer with the
// object.
void* NFS_THISCALL CopyTable_517f80(void* self, const void* title,
                                    unsigned count,
                                    const void* const* entries) {
    using CopyFn = void*(void*, const void*);
    ::nfs::CodeAt<CopyFn>(0x00461180u)(self, title);
    At<unsigned>(self, 0x800) = count;
    if (count == 0) {
        return self;
    }
    unsigned char* slot = static_cast<unsigned char*>(self) + 0x804;
    for (unsigned index = 0; index < count; ++index) {
        ::nfs::CodeAt<CopyFn>(0x00461180u)(slot, entries[index]);
        slot += 0x100;
    }
    return self;
}

// A constructor whose whole body is zeroes, written out one field at a time
// rather than as a fill: at -O3 a loop over this range would become a memset
// and the original makes no call there. The call in the middle clears the
// first three words and puts -1 into the fourth, and it stands where the
// original put it because it writes over +0x00 and +0x0C, which nothing here
// touches. The byte at +0x18 is the one exception to the zeroes.
void* NFS_THISCALL Construct_517ff0(void* self) {
    At<unsigned>(self, 0x40) = 0;
    At<unsigned char>(self, 0x14) = 0;
    At<unsigned>(self, 0xc8) = 0;
    At<unsigned>(self, 0x30) = 0;
    ::nfs::CodeAt<void NFS_THISCALL(void*)>(0x007f3d0bu)(self);
    At<unsigned>(self, 0xbc) = 0;
    At<unsigned char>(self, 0x15) = 0;
    At<unsigned char>(self, 0x16) = 0;
    At<unsigned char>(self, 0x17) = 0;
    At<unsigned char>(self, 0x19) = 0;
    At<unsigned char>(self, 0x1a) = 0;
    At<unsigned char>(self, 0x1b) = 0;
    At<unsigned char>(self, 0x1c) = 0;
    At<unsigned char>(self, 0x1d) = 0;
    At<unsigned char>(self, 0x1e) = 0;
    At<unsigned char>(self, 0x1f) = 0;
    At<unsigned char>(self, 0x20) = 0;
    At<unsigned char>(self, 0x21) = 0;
    At<unsigned char>(self, 0x22) = 0;
    At<unsigned char>(self, 0x23) = 0;
    At<unsigned char>(self, 0x24) = 0;
    At<unsigned char>(self, 0x25) = 0;
    At<unsigned char>(self, 0x26) = 0;
    At<unsigned char>(self, 0x27) = 0;
    At<unsigned char>(self, 0x28) = 0;
    At<unsigned char>(self, 0x29) = 0;
    At<unsigned char>(self, 0x2a) = 0;
    At<unsigned char>(self, 0x2b) = 0;
    At<unsigned char>(self, 0x2c) = 0;
    At<unsigned char>(self, 0x2d) = 0;
    At<unsigned char>(self, 0x2e) = 0;
    At<unsigned char>(self, 0x2f) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x50) = 0;
    At<unsigned char>(self, 0x18) = 1;
    return self;
}

// Drops the global that names the current object and frees the block at
// +0x34. The original goes through the relay at 0x00652B00; see the head of
// this file for why the far end is used instead.
void NFS_THISCALL Release_518070(void* self) {
    Global<unsigned>(NFS_AT(bss_0091CB20)) = 0;
    ::nfs::memory::runtime::Release(At<void*>(self, 0x34));
}

// -- The pair of switches on the handle at +0xC8. --

void NFS_THISCALL Enable_518200(void* self) {
    At<unsigned char>(self, 0x18) = 1;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = 0x20;
    static_cast<::nfs::save::StorageInterface*>(At<void*>(self, 0xc8))->UpdateFlags(1, 0x4000);
}

// The mirror image, minus the store into 0x0091CBAC: turning it off leaves
// that global where turning it on had put it.
void NFS_THISCALL Disable_518230(void* self) {
    At<unsigned char>(self, 0x18) = 0;
    static_cast<::nfs::save::StorageInterface*>(At<void*>(self, 0xc8))->UpdateFlags(0, 0x4000);
}

// The length of the string 0x006CBE20 answers with -- which is a constant
// address, and the string at it is empty, so this is a very long way of
// saying zero. The original loads +0xD0 into ecx first; 0x006CBE20 is ours
// now and never reads it, and the load is dead. The convention stays thiscall
// all the same: the original does read ecx, and a caller that fills it is
// entitled to be told so.
unsigned NFS_THISCALL NameLength_518350(void*) {
    return str::Length(MemoryCardImp::Prefix(nullptr));
}

// An index into the table the current object keeps at +0x10.
void* Lookup_518380(int index) {
    void* const current = NFS_OBJ(bss_0091CB20, .field_00);
    return ::nfs::Named<void*(void*, int)>(&::nfs::net::Entry_7f0f48)(At<void*>(current, 0x10),
                                                     index);
}

// -- Four that forward to the handle at +0xC8 and differ only in their gate. --

void NFS_THISCALL Post_5183c0(void* self, int value) {
    if (::nfs::replay::PlaybackStateWord() != 0) {
        return;
    }
    ::nfs::CodeAt<RelayOneFn>(0x007f3c7fu)(At<void*>(self, 0xc8), value);
}

// Not a member: the object comes from the global. The flag is inverted on the
// way through -- a zero argument sends a one.
void PostCurrent_5183e0(int value, unsigned char flag) {
    void* const current = NFS_OBJ(bss_0091CB20, .field_00);
    if (current == nullptr) {
        return;
    }
    static_cast<::nfs::save::StorageInterface*>(At<void*>(current, 0xc8))->UpdateFlags(flag == 0 ? 1 : 0, value);
}

// Only while the byte at +0x14 is set, and it is cleared behind the call.
void NFS_THISCALL Flush_518410(void* self, int value) {
    if (At<unsigned char>(self, 0x14) == 0) {
        return;
    }
    ::nfs::CodeAt<RelayOneFn>(0x007f3c69u)(At<void*>(self, 0xc8), value);
    At<unsigned char>(self, 0x14) = 0;
}

// The state kept in the byte at +0x1A goes out inverted, with -1 beside it.
void NFS_THISCALL Toggle_518820(void* self, unsigned char state) {
    At<unsigned char>(self, 0x1a) = state;
    static_cast<::nfs::save::StorageInterface*>(At<void*>(self, 0xc8))->UpdateFlags(state == 0 ? 1 : 0, -1);
}

// -- Three that put the object into a numbered state. --
//
// The same five stores and the same gated forward every time; what differs is
// the number that goes into +0x40, the number that goes out, and whether the
// whole thing is skipped when +0x40 is already set. The stack argument none
// of them reads is there for the four bytes they remove on the way out.

template <unsigned State, int Sent>
void NFS_THISCALL EnterState(void* self, unsigned) {
    At<unsigned>(self, 0x38) = 0;
    At<unsigned char>(self, 0x14) = 0;
    At<unsigned>(self, 0x40) = State;
    At<unsigned short>(self, 0x48) = 0;
    if (::nfs::replay::PlaybackStateWord() != 0) {
        return;
    }
    static_cast<::nfs::save::StorageInterface*>(At<void*>(self, 0xc8))->BeginStatus(Sent);
}

template <unsigned State, int Sent>
void NFS_THISCALL EnterStateIfIdle(void* self, unsigned unused) {
    if (At<unsigned>(self, 0x40) != 0) {
        return;
    }
    EnterState<State, Sent>(self, unused);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005169d0, nfs::frontend::PostScaled_5169d0);
NFS_DIAGNOSTIC_CODE(0x005169d0, nfs::frontend::PostScaled_5169d0);
NFS_BIND_CODE(0x00516a20, nfs::frontend::PostZero_516a20);
NFS_DIAGNOSTIC_CODE(0x00516a20, nfs::frontend::PostZero_516a20);
NFS_BIND_CODE(0x00516a70, nfs::frontend::TakeThenRelease_516a70);
NFS_DIAGNOSTIC_CODE(0x00516a70, nfs::frontend::TakeThenRelease_516a70);
NFS_BIND_CODE(0x00516b90, nfs::frontend::NameMatches_516b90);
NFS_DIAGNOSTIC_CODE(0x00516b90, nfs::frontend::NameMatches_516b90);
// src/game/frontend/legacy/callasmethodfourth.cpp and src/game/frontend/legacy/records.cpp
// reach this function by address; with the hook in place those call sites
// name the code that lives there -- `CodeAt`.
NFS_BIND_CODE(0x00516be0, nfs::frontend::Emit_516be0);
NFS_DIAGNOSTIC_CODE(0x00516be0, nfs::frontend::Emit_516be0);
NFS_BIND_CODE(0x00516c50, nfs::frontend::PostScreenEvent);
NFS_DIAGNOSTIC_CODE(0x00516c50, nfs::frontend::PostScreenEvent);
NFS_BIND_CODE(0x00516c70, nfs::frontend::Emit_516c70);
NFS_DIAGNOSTIC_CODE(0x00516c70, nfs::frontend::Emit_516c70);
NFS_BIND_CODE(0x00516c90, nfs::frontend::Emit_516c90);
NFS_DIAGNOSTIC_CODE(0x00516c90, nfs::frontend::Emit_516c90);
NFS_BIND_CODE(0x00516cc0, nfs::frontend::Emit_516cc0);
NFS_DIAGNOSTIC_CODE(0x00516cc0, nfs::frontend::Emit_516cc0);
NFS_BIND_CODE(0x00516f70, nfs::frontend::Sync_516f70);
NFS_DIAGNOSTIC_CODE(0x00516f70, nfs::frontend::Sync_516f70);
NFS_BIND_CODE(0x00517290, nfs::frontend::Store_517290);
NFS_DIAGNOSTIC_CODE(0x00517290, nfs::frontend::Store_517290);
NFS_BIND_CODE(0x005172c0, nfs::frontend::ElapsedOver_5172c0);
NFS_DIAGNOSTIC_CODE(0x005172c0, nfs::frontend::ElapsedOver_5172c0);
NFS_BIND_CODE(0x00517330, nfs::frontend::AllocateShaped_517330);
NFS_DIAGNOSTIC_CODE(0x00517330, nfs::frontend::AllocateShaped_517330);
NFS_BIND_CODE(0x00517470, nfs::frontend::AllocateNamed_517470);
NFS_DIAGNOSTIC_CODE(0x00517470, nfs::frontend::AllocateNamed_517470);
NFS_BIND_CODE(0x00517520, nfs::frontend::Construct_517520);
NFS_DIAGNOSTIC_CODE(0x00517520, nfs::frontend::Construct_517520);
NFS_BIND_CODE(0x00517660, nfs::frontend::PollThenBind_517660);
NFS_DIAGNOSTIC_CODE(0x00517660, nfs::frontend::PollThenBind_517660);
NFS_BIND_CODE(0x00517690, nfs::frontend::PollThenBind_517690);
NFS_DIAGNOSTIC_CODE(0x00517690, nfs::frontend::PollThenBind_517690);
NFS_BIND_CODE(0x005178b0, nfs::frontend::LookupMovieValue_5178b0);
NFS_DIAGNOSTIC_CODE(0x005178b0, nfs::frontend::LookupMovieValue_5178b0);
NFS_BIND_CODE(0x005179e0, nfs::frontend::MoviePlayer_GetMillisecondsPerFrame);
NFS_DIAGNOSTIC_CODE(0x005179e0, nfs::frontend::MoviePlayer_GetMillisecondsPerFrame);
NFS_BIND_CODE(0x00517a00, nfs::frontend::Pick_517a00);
NFS_DIAGNOSTIC_CODE(0x00517a00, nfs::frontend::Pick_517a00);
NFS_BIND_CODE(0x00517a80, nfs::frontend::Ready_517a80);
NFS_DIAGNOSTIC_CODE(0x00517a80, nfs::frontend::Ready_517a80);
NFS_BIND_CODE(0x00517ac0, nfs::frontend::Advance_517ac0);
NFS_DIAGNOSTIC_CODE(0x00517ac0, nfs::frontend::Advance_517ac0);
NFS_BIND_CODE(0x00517b00, nfs::frontend::Restart_517b00);
NFS_DIAGNOSTIC_CODE(0x00517b00, nfs::frontend::Restart_517b00);
NFS_BIND_CODE(0x00517b10, nfs::frontend::RestartCurrent_517b10);
NFS_DIAGNOSTIC_CODE(0x00517b10, nfs::frontend::RestartCurrent_517b10);
NFS_BIND_CODE(0x00517b30, nfs::frontend::MarkTutorial_517b30);
NFS_DIAGNOSTIC_CODE(0x00517b30, nfs::frontend::MarkTutorial_517b30);
NFS_BIND_CODE(0x00517c30, nfs::frontend::Construct_517c30);
NFS_DIAGNOSTIC_CODE(0x00517c30, nfs::frontend::Construct_517c30);
NFS_BIND_CODE(0x00517da0, nfs::frontend::ReadFlag_517da0);
NFS_DIAGNOSTIC_CODE(0x00517da0, nfs::frontend::ReadFlag_517da0);
NFS_BIND_CODE(0x00517dc0, nfs::frontend::ReadRecord_517dc0);
NFS_DIAGNOSTIC_CODE(0x00517dc0, nfs::frontend::ReadRecord_517dc0);
NFS_BIND_CODE(0x00517e70, nfs::frontend::WriteGated_517e70);
NFS_DIAGNOSTIC_CODE(0x00517e70, nfs::frontend::WriteGated_517e70);
NFS_BIND_CODE(0x00517f60, nfs::frontend::Write_517f60);
NFS_DIAGNOSTIC_CODE(0x00517f60, nfs::frontend::Write_517f60);
NFS_BIND_CODE(0x00517f80, nfs::frontend::CopyTable_517f80);
NFS_DIAGNOSTIC_CODE(0x00517f80, nfs::frontend::CopyTable_517f80);
NFS_BIND_CODE(0x00517ff0, nfs::frontend::Construct_517ff0);
NFS_DIAGNOSTIC_CODE(0x00517ff0, nfs::frontend::Construct_517ff0);
NFS_BIND_CODE(0x00518070, nfs::frontend::Release_518070);
NFS_DIAGNOSTIC_CODE(0x00518070, nfs::frontend::Release_518070);
NFS_BIND_CODE(0x00518200, nfs::frontend::Enable_518200);
NFS_DIAGNOSTIC_CODE(0x00518200, nfs::frontend::Enable_518200);
NFS_BIND_CODE(0x00518230, nfs::frontend::Disable_518230);
NFS_DIAGNOSTIC_CODE(0x00518230, nfs::frontend::Disable_518230);
NFS_BIND_CODE(0x00518350, nfs::frontend::NameLength_518350);
NFS_DIAGNOSTIC_CODE(0x00518350, nfs::frontend::NameLength_518350);
NFS_BIND_CODE(0x00518380, nfs::frontend::Lookup_518380);
NFS_DIAGNOSTIC_CODE(0x00518380, nfs::frontend::Lookup_518380);
NFS_BIND_CODE(0x005183c0, nfs::frontend::Post_5183c0);
NFS_DIAGNOSTIC_CODE(0x005183c0, nfs::frontend::Post_5183c0);
NFS_BIND_CODE(0x005183e0, nfs::frontend::PostCurrent_5183e0);
NFS_DIAGNOSTIC_CODE(0x005183e0, nfs::frontend::PostCurrent_5183e0);
NFS_BIND_CODE(0x00518410, nfs::frontend::Flush_518410);
NFS_DIAGNOSTIC_CODE(0x00518410, nfs::frontend::Flush_518410);
NFS_BIND_CODE(0x00518820, nfs::frontend::Toggle_518820);
NFS_DIAGNOSTIC_CODE(0x00518820, nfs::frontend::Toggle_518820);
NFS_BIND_CODE(0x00518840, nfs::frontend::EnterState<2, -1>);
NFS_DIAGNOSTIC_CODE(0x00518840, nfs::frontend::EnterState<2, -1>);
NFS_BIND_CODE(0x00518870, nfs::frontend::EnterStateIfIdle<8, 1>);
NFS_DIAGNOSTIC_CODE(0x00518870, nfs::frontend::EnterStateIfIdle<8, 1>);
NFS_BIND_CODE(0x005188b0, nfs::frontend::EnterStateIfIdle<9, 1>);
NFS_DIAGNOSTIC_CODE(0x005188b0, nfs::frontend::EnterStateIfIdle<9, 1>);
