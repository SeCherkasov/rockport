#include "game/net/sessions/online_manager_storage.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/vehicle_events.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::net {
float NFS_THISCALL ReadFloat_78f9b0(void* self);
}  // namespace nfs::net
namespace nfs::race {
void NFS_THISCALL Adopt_5ddee0(void* self, unsigned value);
void NFS_THISCALL FinishRace_5e97b0(void* self);
void NFS_THISCALL StoreGridCell_5dc260(void* self, unsigned row, unsigned column, float value);
}  // namespace nfs::race
namespace nfs::world {
void* NFS_THISCALL FindRacerInfo_754c30(void* self, void** found);
}  // namespace nfs::world


// 0x00758B30 -- take one meter update off the bit stream and put it back into
// the object it belongs to.
//
// thiscall, `ret 0x4`: the object in ecx, the stream on the stack. The only
// caller is 0x00758E90, which reads a byte off the same stream, picks
// `[this + kind*4 + 8]` out of its own table and hands the chosen sub-object
// here with `push edi` (the stream) at 0x00758EBC. The `mov eax,ecx` on the
// line above it is dead: the first thing this body does with eax is
// `mov eax,fs:0`.
//
// -- why net -------------------------------------------------------------
//
// The band is 0x0075xxxx and the routing verdict is `net`, and the body agrees
// on both ends. Everything it reads comes from the bit reader at 0x0078A3A0 /
// 0x0078F8C0 / 0x0078F9B0, which live in `nfs::net` (src/game/net/sessions/sessiontable.cpp),
// and the only caller's caller is 0x007A0D10 in src/game/net/legacy/fragmentring.cpp,
// which reassembles a wire buffer out of a fragment ring and hands the decoded
// block to 0x00758E90 on the collector at 0x009B0FA0. This is the receive half
// of that traffic: nothing here builds anything, it only unpacks.
//
// What it unpacks into is the object src/game/race/legacy/advancemeter.cpp works
// on, and the offsets are read from there rather than guessed: +0x18 the rate,
// +0x28 the row in the shared bank, +0x12C four marks a word apart with their
// four owners at +0x13C, +0x150 the carried figure and +0x154 the running
// byte. The shared bank is the session pointer at 0x0091E000, whose current
// thing is at +0x1968 and whose grid of floats starts at +0x19BC, sixteen
// words to a row. Offsets +0xFC, +0x100, +0x108, +0x114, +0x124 and +0x128 are
// written here and nowhere else we have restored; they are left as numbers.
//
// -- the SEH frame ---------------------------------------------------------
//
// The original opens with the MSVC exception prologue -- `push -1`, the scope
// table at 0x0088105F, the old `fs:0` -- and it is not reproduced: the module
// is built `-fno-exceptions` and there is no unwinder beside the game. What
// the frame guards is visible in the try level, and it is one thing only: the
// level goes to nought at 0x00758BEE and back to -1 at 0x00758BFF, so the
// guarded span is the single `call 0x00621B60` at 0x00758BFA -- the
// constructor half of a `new` whose twelve bytes came from 0x00627400 one
// instruction earlier. Were that constructor to throw, the frame would give
// the block back. It cannot throw here (0x00621B60 is ours, and it stores two
// words), and the result of the `new` is dropped on the floor by the original
// anyway: the pointer goes into a frame slot at 0x00758BE8 that nothing reads
// again. The same shape is written up at 0x00611ADE in
// src/game/attrib/legacy/racefinished.cpp.
//
// -- the stack cookie ------------------------------------------------------
//
// There is none: MSVC 7.1 put /GS checks only on frames holding a character
// array it could see, and the thirty-two bytes read at 0x00758B97 are a word
// buffer to this compiler.
//
// -- what the body does ----------------------------------------------------
//
// Three eight-bit reads, of which only the third is kept. The first lands in a
// frame word at 0x00758B54 that nothing reads; the second and the third land
// in the incoming argument slot, one over the other -- MSVC reuses that slot
// as scratch once esi holds the stream -- so the second is consumed and
// thrown away too. The third is the kind, and it is read back as a byte twice:
// at 0x00758BB2 to pick the branch and at 0x00758E5A to pass on.
//
// Then thirty-two bytes with a count in front of them (0x0078F8C0), and a
// lookup at 0x00754C30 which answers the meter object and, on the way, writes
// a second object into a frame word through the pointer it is handed. That
// second word is only ever read on the path where the lookup succeeded, which
// is the only path on which 0x00754C30 writes it (0x00754C85).
//
// The kind then picks one of four things, and only when the lookup answered:
// 8 allocates and constructs the twelve-byte node described above, 9 stops the
// timers (0x006002C0), 11 does nothing at all, and anything else settles the
// run (0x005E97B0).
//
// One bit follows. If it is not exactly one the rest of the payload is not
// there and the body goes straight to the tail. If it is, and the lookup
// failed, seven floats and five words are read and dropped -- and that is one
// float short of what the storing path reads, which is EA's arithmetic, not a
// misreading here: the storing path takes eight floats before its first word
// (0x00758C2E through 0x00758C96), the dropping path seven (0x00758D70 through
// 0x00758DA6). It is written out as it stands.
//
// The storing path lays the eight floats out over the object, then a word into
// +0x114, and then splits: when the session has a current thing whose kind is
// one, a float per row of the bank goes into the shared grid at the object's
// own column (+0x0C), the row count being asked again on every turn; otherwise
// four marks and their four owners are read into +0x12C and +0x13C.
//
// The tail runs on every path. Sixteen sixteen-bit values from the counted
// buffer are merged into the table at +0x122C of the sub-object, each cell
// keeping the larger of the two; +0x1144 is set to three unless it already is;
// and the collector at 0x009B0FA0 is posted the object's index and its +0x10
// with the kind. That last pair is read without a guard, so a lookup that
// failed while the bit was nought faults here -- the original does exactly the
// same, and the pointer is passed through the barrier below so that GCC cannot
// walk the non-nullness back up and delete the guards that are written above.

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

void* Inside(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The bank of everything the session owns. A pointer, not the data: the
// original loads `ds:0x0091E000` and then indexes what came back.
constexpr auto kSession = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr unsigned kCurrentAt = 0x1968u;

// The collector the caller's caller also names, 0x009B0FA0.
constexpr auto kCollector = NFS_DATA_LOCATION(onlineManagerStorage);

// The object being filled in, by the names src/game/race/legacy/advancemeter.cpp
// proved for the same layout.
constexpr unsigned kIndexAt = 0x00cu;
constexpr unsigned kSecondAt = 0x010u;
constexpr unsigned kRateAt = 0x018u;
constexpr unsigned kRowAt = 0x028u;
constexpr unsigned kRunAt = 0x14cu;   // sub-object: +0x150 carried, +0x154 running
constexpr unsigned kMarksAt = 0x12cu;
constexpr unsigned kMarkOwnersAt = 0x13cu;

// And the sub-object this call was dispatched to.
constexpr unsigned kMergeTableAt = 0x122cu;
constexpr unsigned kStageAt = 0x1144u;
constexpr unsigned kMergeCells = 16u;

// 0x0078F9B0, ours. One word, answered on the x87 stack. Bare `ret`, this in
// ecx: nothing on the stack at all.
using ReadFloatFn = float NFS_THISCALL(void* self);

// 0x00754C30. This in ecx, `ret 0x4`. Walks the session's list for the entry
// this sub-object belongs to, answers it, and writes a second object through
// the pointer it is handed -- but only on the path that answers non-null.
using LookupFn = void* NFS_THISCALL(void* self, void** found);



// 0x006002C0, nfs::race::StopTimers<0x1D>. This in ecx, bare `ret`.
using StopTimersFn = void NFS_THISCALL(void* self);

// 0x005E97B0 -- the run is over; settle it. This in ecx, bare `ret`.
using SettleFn = void NFS_THISCALL(void* self);

// 0x005DDEE0, nfs::race::Adopt_5ddee0. This in ecx, `ret 0x4`: takes the
// word into +0x04 and clears the byte at +0x08. The original hands it the
// float it has just read, stored down to four bytes and picked back up as an
// integer at 0x00758C33 -- so the argument is a bit pattern, not a number.
using AdoptFn = void NFS_THISCALL(void* self, unsigned value);

// 0x005FAA20 -- which of the session's kinds the current thing is. This in
// ecx, bare `ret`.

// 0x005FBA00 -- how many rows of the bank are in play. This in ecx, bare
// `ret`.
using RowCountFn = int NFS_THISCALL(void* current);

// 0x005DC260, nfs::race::StoreGridCell_5dc260. This in ecx, `ret 0xC`:
// row, column and the value, the grid being sixteen words to a row.
using StoreCellFn = void NFS_THISCALL(void* self, unsigned row, unsigned column,
                                      float value);

// 0x00755140. This in ecx from a literal at 0x00758E69, `ret 0x10`. The same
// call is written up at 0x00611AFC in src/game/attrib/legacy/racefinished.cpp.
using PostFn = void NFS_THISCALL(void* self, unsigned index, unsigned place,
                                 unsigned zero, unsigned kind);

void ReadBits(void* stream, unsigned* out, int count) {
    ::nfs::net::BitStreamRecord::Read(stream, out, count);
}

float ReadFloat(void* stream) {
    return ::nfs::Named<ReadFloatFn>(&::nfs::net::ReadFloat_78f9b0)(stream);
}

unsigned ReadWord(void* stream) {
    unsigned value = 0u;
    ReadBits(stream, &value, 0x20);
    return value;
}

unsigned ReadByte(void* stream) {
    unsigned value = 0u;
    ReadBits(stream, &value, 8);
    return value;
}


}  // namespace

void NFS_THISCALL ReadMeterUpdate_758b30(void* self, void* stream) {
    // Three eight-bit reads; the first two are dropped where they land.
    ReadByte(stream);
    ReadByte(stream);
    const unsigned char kind = static_cast<unsigned char>(ReadByte(stream));

    // The count comes off the wire in front of the bytes, so a short packet
    // leaves the tail of this buffer as it found it -- and the merge at the
    // bottom reads all sixteen cells regardless. That is what the original
    // does; the buffer is not cleared first.
    alignas(4) unsigned short received[kMergeCells];
    ::nfs::net::BitStreamRecord::ReadCounted(
        stream, reinterpret_cast<unsigned char*>(received), 0x20u);

    void* found = nullptr;
    void* const meter = ::nfs::Named<LookupFn>(&::nfs::world::FindRacerInfo_754c30)(self, &found);

    if (meter != nullptr) {
        if (kind == 8u) {
            // The `new` at 0x00758BDE, and the block it guards with the frame.
            if (found != nullptr) {
                void* const node =
                    ::nfs::message::EventArena::Allocate(0xcu);
                if (node != nullptr) {
                    ::nfs::message::EngineBlownEvent::Initialize(
                        static_cast<::nfs::message::EngineBlownEvent*>(node),
                        At<unsigned>(found, 0x8u));
                }
            }
        } else if (kind == 9u) {
            ::nfs::CodeAt<StopTimersFn>(0x006002c0u)(meter);
        } else if (kind != 11u) {
            ::nfs::Named<SettleFn>(&::nfs::race::FinishRace_5e97b0)(meter);
        }
    }

    unsigned present = 0u;
    ReadBits(stream, &present, 1);

    if (present == 1u) {
        if (meter == nullptr) {
            // Seven, not eight: see the note above.
            for (unsigned step = 0u; step < 7u; ++step) {
                ReadFloat(stream);
            }
            ReadWord(stream);
            for (unsigned step = 0u; step < 4u; ++step) {
                ReadFloat(stream);
                ReadWord(stream);
            }
        } else {
            ::nfs::Named<AdoptFn>(&::nfs::race::Adopt_5ddee0)(
                Inside(meter, kRunAt),
                __builtin_bit_cast(unsigned, ReadFloat(stream)));
            At<int>(meter, kRowAt) = ::nfs::math::IntegerConversion::ToInt32(ReadFloat(stream));
            At<float>(meter, kRateAt) = ReadFloat(stream);
            At<float>(meter, 0xfcu) = ReadFloat(stream);
            At<float>(meter, 0x100u) = ReadFloat(stream);
            At<float>(meter, 0x108u) = ReadFloat(stream);
            At<float>(meter, 0x124u) = ReadFloat(stream);
            At<float>(meter, 0x128u) = ReadFloat(stream);
            At<unsigned>(meter, 0x114u) = ReadWord(stream);

            bool marks = true;
            void* const current =
                At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kSession)), kCurrentAt);
            if (current != nullptr &&
                static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(current)->RaceType()) == 1) {
                marks = false;

                void* const again =
                    At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kSession)), kCurrentAt);
                int rows = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(again)->LapCount());
                unsigned row = 0u;
                while (rows > 0 && static_cast<int>(row) < rows) {
                    // The column, the bank and the value are taken in the
                    // order the original takes them: the column is reread on
                    // every turn (0x00758CF1) and so is the bank pointer.
                    const unsigned column = At<unsigned>(meter, kIndexAt);
                    void* const bank = Global<void*>(NFS_LOCATION_ADDRESS(kSession));
                    const float value = ReadFloat(stream);
                    ::nfs::Named<StoreCellFn>(&::nfs::race::StoreGridCell_5dc260)(bank, row, column,
                                                            value);
                    ++row;
                    rows = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kSession)), kCurrentAt))->LapCount());
                }
            }

            if (marks) {
                // One cursor over both, as the original walks it: the mark a
                // word behind, its owner sixteen bytes on.
                unsigned char* const base = static_cast<unsigned char*>(meter);
                float* const mark = reinterpret_cast<float*>(base + kMarksAt);
                unsigned* const owner =
                    reinterpret_cast<unsigned*>(base + kMarkOwnersAt);
                for (unsigned step = 0u; step < 4u; ++step) {
                    mark[step] = ReadFloat(stream);
                    owner[step] = ReadWord(stream);
                }
            }
        }
    }

    // Sixteen cells, each keeping the larger of what it held and what came
    // off the wire. The original stores every cell back whether it changed or
    // not, and compares the two zero-extended, so signed and unsigned agree.
    unsigned short* const table = reinterpret_cast<unsigned short*>(
        static_cast<unsigned char*>(self) + kMergeTableAt);
    for (unsigned cell = 0u; cell < kMergeCells; ++cell) {
        table[cell] =
            received[cell] > table[cell] ? received[cell] : table[cell];
    }

    if (At<int>(self, kStageAt) != 3) {
        At<int>(self, kStageAt) = 3;
    }

    // Read without a guard, exactly as the original reads them. The barrier
    // keeps GCC from carrying the non-nullness back up over the two tests
    // above and deleting them.
    void* const posted = ::nfs::Opaque(meter);
    ::nfs::CodeAt<PostFn>(0x00755140u)(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kCollector)), At<unsigned>(posted, kIndexAt),
        At<unsigned>(posted, kSecondAt), 0u, kind);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00758b30, nfs::net::ReadMeterUpdate_758b30);
NFS_DIAGNOSTIC_CODE(0x00758b30, nfs::net::ReadMeterUpdate_758b30);
