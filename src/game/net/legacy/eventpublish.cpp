#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/time/clock.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
unsigned NFS_THISCALL Elapsed_735840(void* self);;
using Elapsed_735840Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL ForwardToSlot_7552a0(void* self, int index, void* writer, int mode);
}  // namespace nfs::net
namespace nfs::race {
long double NFS_THISCALL Remaining_7359f0(void* self, unsigned now);
}  // namespace nfs::race
namespace nfs::time {
}  // namespace nfs::time


// Three event publishers from the 0x0079F000 band.
//
// They are one shape written three times: open a 0x40C-byte record on the
// stack, write a handful of clamped fields into it a bit at a time, then hand
// the finished record to the sink. Two of them end at the sink directly
// (0x0078B090); the third hands its record to 0x0079F400, which finds the sink
// for it. The record and the field writers are the same ones telemetry.cpp
// already describes -- see src/game/net/legacy/telemetry.cpp for the layout and for
// the arithmetic that turns the bit count into a byte length.
//
// A field is written as `value - floor`, with `value` first pulled into
// [floor, ceiling]; floor, ceiling and the bit width live as a triple of
// consecutive globals, and each field names its own triple. The one at
// 0x009B46D4 is the common one, shared with telemetry.cpp; 0x0079FA30 uses two
// more of its own.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x007C4B80 -- the runtime's _ftol. It takes nothing on the stack and answers
// in edx:eax; only the low half is ever used here.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

using PublishFn = void NFS_THISCALL(void* self, void* owner, void* record,
                                    int length, int extra);
// 0x0079F090 -- cdecl, one argument, plain `ret`.
using PickFn = void*(unsigned key);
// 0x0078C380 -- thiscall, one stack argument, `ret 4`.
using LookupFn = void* NFS_THISCALL(void* self, unsigned key);
// 0x007415D0 -- thiscall, two stack arguments, `ret 8`.
using NoteFn = void NFS_THISCALL(void* self, unsigned key, void* record);
// 0x00735840 -- thiscall, no stack arguments, plain `ret`.
using ElapsedFn = unsigned NFS_THISCALL (void* self);
// 0x007359F0 -- thiscall, one stack argument, `ret 4`. The answer comes back
// on the coprocessor stack and the original narrows it with `fstp DWORD PTR`
// at 0x0079FC15, so it is taken wide here and narrowed in one written step.
using SampleFn = long double NFS_THISCALL(void* self, unsigned stamp);
// 0x0045CE40 -- the game's timer read; cdecl, no arguments.
// 0x007552A0 -- thiscall, three stack arguments, `ret 0xC`.
using ReportFn = void NFS_THISCALL(void* self, int index, void* record,
                                   int detail);
// 0x0079F400 -- cdecl, four arguments, plain `ret`.
using ForwardFn = unsigned (unsigned key, int kind, void* record, int extra);

// The record the whole band writes into: 0x400 bytes of payload, the bit
// cursor that says how far the writing has got, the one the reading uses, and
// a byte that says the record is open. Only the writing cursor is read back
// here, and only to work the byte length out of it.
struct Record : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Record) == sizeof(::nfs::net::BitStreamRecord));

void OpenRecord(Record* record) {
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;
}

// One clamped field. `triple` is the address of the bit width; the floor and
// the ceiling follow it. The original writes the clamp the other way round --
// `if (floor > value) value = floor` -- which is the same question asked from
// the other side.
void WriteField(Record* record, int value, unsigned triple) {
    const int floor = Global<int>(triple + 4u);
    int chosen = value;
    if (chosen < floor) {
        chosen = floor;
    }
    const int ceiling = Global<int>(triple + 8u);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(
        record, static_cast<unsigned>(chosen - floor), Global<int>(triple));
}

void WriteWord(Record* record, unsigned value) {
    ::nfs::net::BitStreamRecord::Write(record, value, 0x20);
}

// The length the sink is told about, worked out exactly as the original works
// it out: the bit cursor times the constant at 0x00890F14, truncated, and
// nudged up by the constant at 0x0089096C when the truncation fell below the
// narrowed product. The narrowing is the original's own `fst DWORD PTR` -- it
// leaves the wide product on the coprocessor stack and compares against the
// four bytes it just stored, so both widths are live at once and have to be
// written as two values here.
int LengthOf(const Record& record) {
    const long double exact =
        static_cast<long double>(record.field_400) * Constant(NFS_AT(earlySharedFloatOneEighth));
    const float narrowed = static_cast<float>(exact);
    long double rounded = static_cast<long double>(TruncateToInt(exact));
    if (rounded < narrowed) {
        rounded += Constant(NFS_AT(sharedUnitAndBaseInterface));
    }
    return TruncateToInt(rounded);
}

// The sink is found in two steps the original runs off one pushed word: a
// cdecl call that leaves the holder in eax, and a thiscall on that holder that
// reads the very same word back off the stack. Written apart they push the key
// twice, which costs one push and says the same thing.
void* SinkFor(unsigned key) {
    void* const holder = ::nfs::CodeAt<PickFn>(0x0079f090u)(key);
    return ::nfs::CodeAt<LookupFn>(0x0078c380u)(holder, key);
}

void Publish(void* sink, Record* record, int extra) {
    ::nfs::CodeAt<PublishFn>(0x0078b090u)(reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()),
                                          At<void*>(sink, 0x9c), record,
                                          LengthOf(*record), extra);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0079F900 -- publish the event that names one of the three entries of the
// table at 0x009B4250.
//
// cdecl, one argument, plain `ret`. The argument is the key the table is
// searched by: three entries of 0x1C bytes, the key at +4 and the word that
// goes on the wire at +0.
//
// The search has no answer for a key that is not there. The original leaves
// ecx zero -- `xor ecx,ecx` at 0x0079F90F -- and reads through it anyway at
// 0x0079F929. That is reproduced, and the pointer goes through nfs::Opaque
// because the zero here is one a branch proves: without the barrier GCC is
// entitled to fold the whole miss away. See the note on literal null
// dereferences in docs/RULES.md.
//
// Four fields go out: the common clamped one at mark zero, the key, the word
// the entry carries, and the global at 0x00905DFC. The last of those is then
// handed, with the record, to 0x007415D0 before the record is published --
// the record is read by that call and written past it, so the order matters.
// ---------------------------------------------------------------------------
void PublishEvent_79f900(unsigned key) {
    const unsigned char* entry = nullptr;
    // The base goes through the barrier: the original holds it in a register
    // and names only the two ends -- `mov eax,0x9b4250` at 0x0079F911, then
    // `cmp DWORD PTR [eax+0x4],edi` and `add eax,0x1c`, against the immediate
    // 0x9b42a4. Left as a literal, -O3 unrolls the four steps into absolute
    // addresses (0x9b4254, 0x9b426c, 0x9b4270, 0x9b4288, 0x9b428c), and the
    // image mentions none of them.
    const auto* const first = ::nfs::OpaqueAt<const unsigned char>(::nfs::net::SessionPeerTableAddress());
    const auto* const end = ::nfs::Opaque(first + ::nfs::net::kSessionPeerTableSize);
    for (const auto* probe = first; probe < end; probe += 0x1c) {
        if (*reinterpret_cast<const unsigned*>(probe + 4) == key) {
            entry = probe;
            break;
        }
    }
    const unsigned carried =
        *reinterpret_cast<const unsigned*>(::nfs::Opaque(entry));

    Record record;
    OpenRecord(&record);
    WriteField(&record, 0, NFS_ADDR(NFS_OBJ(bss_009B45A8, .bit_count)));
    WriteWord(&record, key);
    WriteWord(&record, carried);

    const unsigned tag = NFS_OBJ(data_00905DFC);
    WriteWord(&record, tag);
    ::nfs::CodeAt<NoteFn>(0x007415d0u)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)),
                                       tag, &record);

    void* const sink = SinkFor(key);
    if (sink == nullptr || At<int>(sink, 0x88) != 3) {
        return;
    }
    Publish(sink, &record, 1);
}

// ---------------------------------------------------------------------------
// 0x0079FB60 -- publish the event that carries one word pulled off a stream.
//
// cdecl, two arguments, plain `ret`. The first is the stream to pull the word
// from, the second the key the sink is found by.
//
// The original walks the table at 0x009B4254 for the key before it does
// anything else and then never looks at the answer: nothing between 0x0079FB90
// and the end reads eax again. The walk touches three words of .data and has
// no other effect, so it is not written out here; it is recorded because the
// next reader of this address will find it in the disassembly and wonder.
//
// The field written third is a float turned into its four bytes. 0x007359F0
// leaves its answer on the coprocessor stack, the original narrows it into the
// frame with `fstp DWORD PTR [esp+8]` and reads those same four bytes straight
// back as a word at 0x0079FC19. Both steps are written out: the narrowing is
// the original's, and reading the bytes through memcpy is what keeps the two
// types off the same access -- see the strict-aliasing note in docs/RULES.md.
// ---------------------------------------------------------------------------
void SessionPacketDispatcher::PublishStreamEvent(BitStreamRecord* stream,
                                                 unsigned key) {
    unsigned pulled = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &pulled, 0x20);

    if (Global<int>(NFS_AT(networkSessionPumpState)) != 6) {
        return;
    }

    Record record;
    OpenRecord(&record);
    WriteField(&record, 0xf, NFS_ADDR(NFS_OBJ(bss_009B45A8, .bit_count)));
    WriteWord(&record, pulled);

    const float sample = static_cast<float>(::nfs::Named<SampleFn>(&::nfs::race::Remaining_7359f0)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)),
                     ::nfs::time::ReadTicker()));
    unsigned bits = 0;
    __builtin_memcpy(&bits, &sample, sizeof(bits));
    WriteWord(&record, bits);

    WriteWord(&record, NFS_OBJ(onlineManagerStorage, .field_44));

    void* const sink = SinkFor(key);
    if (sink == nullptr || At<int>(sink, 0x88) != 3) {
        return;
    }
    Publish(sink, &record, 0);
}

// ---------------------------------------------------------------------------
// 0x0079FA30 -- publish the event that carries the elapsed figure and two
// clamped numbers, and hand it on rather than to the sink directly.
//
// cdecl, two arguments, plain `ret`. Neither is read until the record is half
// written, and the whole body is refused twice at the head: once when the flag
// at 0x009B0858 is clear, and once when the slot the global at 0x00905DFC
// indexes in the array at 0x009B0FA8 is empty. Both refusals are plain returns
// and do nothing else -- there is no lock here to drop.
//
// Three clamped fields, each with its own triple: the common one at 0x009B46D4
// at mark four, the global at 0x00905DFC against 0x009B4404, and the low four
// bits of the second argument against 0x009B456C. Between the second and the
// third the record is not touched, so the order of the reads is the order the
// original wrote them in and nothing else depends on it.
//
// The report call at 0x007552A0 reads the record and the forwarder at
// 0x0079F400 takes it after that; the forwarder is cdecl and is handed the
// first argument, the mark, the record and a zero.
// ---------------------------------------------------------------------------
void PublishEvent_79fa30(unsigned key, int detail) {
    if (Global<int>(NFS_AT(activeWorldInstance)) == 0) {
        return;
    }
    const int index = Global<int>(NFS_AT(data_00905DFC));
    if (Global<void*>(NFS_ADDR(NFS_OBJ(onlineManagerStorage, .field_08[0])) +
                      4u * static_cast<unsigned>(index)) ==
        nullptr) {
        return;
    }

    Record record;
    OpenRecord(&record);
    WriteField(&record, 4, NFS_ADDR(NFS_OBJ(bss_009B45A8, .bit_count)));

    WriteWord(&record, static_cast<unsigned>(::nfs::Named<::nfs::race::Elapsed_735840Fn>(&::nfs::race::Elapsed_735840)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))));

    // Read afresh, as the original reads it afresh at 0x0079FAC1: the calls
    // between the two reads are entitled to have moved it.
    const int current = Global<int>(NFS_AT(data_00905DFC));
    WriteField(&record, current, NFS_ADDR(NFS_OBJ(bss_009B42D8, .bit_count)));
    WriteField(&record, detail & 0xf,
               NFS_ADDR(NFS_OBJ(bss_009B4440, .bit_count)));

    ::nfs::Named<ReportFn>(&::nfs::net::ForwardToSlot_7552a0)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)),
                                         current, &record, detail);
    ::nfs::CodeAt<ForwardFn>(0x0079f400u)(key, 4, &record, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f900, nfs::net::PublishEvent_79f900);
NFS_DIAGNOSTIC_CODE(0x0079f900, nfs::net::PublishEvent_79f900);
NFS_BIND_CODE(0x0079fb60, nfs::net::SessionPacketDispatcher::PublishStreamEvent);
NFS_DIAGNOSTIC_CODE(0x0079fb60, nfs::net::SessionPacketDispatcher::PublishStreamEvent);
NFS_BIND_CODE(0x0079fa30, nfs::net::PublishEvent_79fa30);
NFS_DIAGNOSTIC_CODE(0x0079fa30, nfs::net::PublishEvent_79fa30);
