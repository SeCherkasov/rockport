#include "game/net/legacy/bitstream_units.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/race/session/session_race_settings.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/net/transport/base64_encoding.h"
#include "game/sim/registered_interface.h"
#include "game/net/rooms/lobbycore.h"
#include "game/race/racers/racer_info.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/frontend/online/onlineracer.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self);
}  // namespace nfs::sweep09



// PackReport, zWorld.obj.

// 0x00741780 -- packs a report of the session into a bit stream, base64s it and
// hands the text to the reporter at 0x0078B670.
//
// The stream is the 0x409-byte object 0x0078F8A0 opens on the frame: a
// 0x400-byte buffer, a bit counter at +0x400, a second word at +0x404 and a
// flag at +0x408. BitStreamRecord::Write receives the value and its width;
// whole words use width 32. A float goes out as its bits: the original writes
// `push ecx` to make room, stores the register-stack value over it with `fstp
// DWORD PTR [esp]`, and the word that lands is written with width 32.
//
// The header is seven fields: a literal 3; how many of the four slots at +0x8,
// +0xC, +0x10 and +0x14 of the owner stand; the mode; one byte off the owner's
// first member; and three globals. The mode is not the raw word at +0x168 of
// `ds:0x0091CF90` but a remapping of it -- 1 becomes 0, 0 becomes 1, 2 stays 2
// and anything else is 0xFF, which is the `or bl,0xff` the prologue opens with.
//
// Then one record per entry of the array `ds:0x0092D84C` holds, whose count
// `ds:0x0092D854` carries. The walk re-reads both the base and the count at the
// end of every turn -- the array is free to move while the foreign calls inside
// the body run -- and it stops early, not merely skipping the entry, when
// 0x005D59F0 does not find the 0x00402840 key on the entry's first member.
//
// The two loops at the end of a record are a sixteen-word block at +0x122C of
// the owner: the first pass sends one bit per non-zero word as a sixteen-bit
// mask, the second sends each non-zero word itself. The mask loop is written
// unrolled four at a time by the original, with the shift count carried in a
// register that starts at 2 and the pointer standing two bytes into the block;
// what it computes is bit i for word i, which is what is written here.
//
// The tail turns the bit counter into a byte count the way the original does:
// a wide quotient, a `fst` that narrows a copy of it into the frame, a
// truncation through `__ftol` (0x007C4B80, which takes st(0) and leaves the
// integer in eax), and a comparison of the truncated value against the narrowed
// quotient that adds one when it fell short. `test ah,0x5` with `jp` skips the
// addition on "not less", the unordered case included, which is what `<` says
// in C++ as well.
//
// What is deliberately not reproduced: the 88 bytes of zeros the original
// writes into the frame at the head of every record (two interleaved runs of
// eleven words, 0x007418C6..0x00741941). Nothing in the body ever reads them --
// they are a local object MSVC constructed and no call was given -- and a
// write nobody reads is not behaviour.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Member(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* const* VtableOf(void* self) {
    return *static_cast<void* const* const*>(self);
}

unsigned Bits(float value) { return __builtin_bit_cast(unsigned, value); }


// 0x005D59F0 -- thiscall, `ret 0x4`; answers the entry held under a key, or
// null. The key here is the code address 0x00402840, which the game uses as
// the identity of a type rather than as something to call.
using FindByKeyFn = void* NFS_THISCALL(void* owner, void* key);

// 0x005E8B20 -- thiscall, `ret 0x4`; turns the handle the entry hands out into
// the state record the rest of the body reads.
using ResolveFn = void* NFS_THISCALL(void* manager, void* handle);

// The three that answer on the register stack, all thiscall and all bare
// `ret`: 0x005DDEC0 on a sub-object at +0x14C, 0x005E3390 on the record
// itself, and 0x005FFFD0 (`ret 0x4`) on the manager with an index.
using ReadValueFn = long double NFS_THISCALL(void* self);
using ReadIndexedFn = long double NFS_THISCALL(void* manager, int index);

// The two virtual slots the walk uses, both thiscall with no stack argument:
// slot 2 of the found entry (`call [edx+0x8]`) and slot 1 of the array element
// (`call [eax+0x4]`).
using VirtualAskFn = void* NFS_THISCALL(void* self);

// 0x00794F80 -- cdecl, bare `ret`, no argument: the reporter singleton.

// 0x0078B670 -- thiscall, `ret 0x4`: takes the text.
using ReportFn = void NFS_THISCALL(void* self, const char* text);

void WriteBits(void* stream, int value, int width) {
    ::nfs::net::BitStreamRecord::Write(stream, value, width);
}

void WriteWord(void* stream, unsigned value) {
    ::nfs::net::BitStreamRecord::Write(stream, value, 32);
}

}  // namespace

// 0x00741780, 1123 bytes. thiscall, bare `ret`: `mov esi,ecx` in the prologue
// and no stack argument at all, so the callee has nothing to take off.
void NFS_THISCALL PackReport_741780(void* self) {
    auto* const obj = static_cast<OnlineManager*>(self);
    if (obj->field_4 == nullptr) {
        return;
    }
    // 0x409 bytes rounded up to a word, which is what the original's frame
    // gives it between the stream and the text buffer.
    unsigned char stream[0x40c];
    char text[0x400];

    const int setting = At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x168u);
    int mode = 0xff;
    if (setting == 1) {
        mode = 0;
    } else if (setting == 0) {
        mode = 1;
    } else if (setting == 2) {
        mode = 2;
    }

    ::nfs::net::BitStreamRecord::Reset(stream);
    WriteBits(stream, 3, 8);

    int standing = 0;
    if (obj->field_8 != nullptr) {
        standing = 1;
    }
    if (obj->field_c != nullptr) {
        ++standing;
    }
    if (obj->field_10 != nullptr) {
        ++standing;
    }
    if (obj->field_14 != nullptr) {
        ++standing;
    }
    WriteBits(stream, static_cast<unsigned char>(standing), 8);
    WriteBits(stream, static_cast<unsigned char>(mode), 8);
    WriteBits(stream, static_cast<::nfs::frontend::OnlineRacer*>(obj->field_4)->field_1149, 8);
    const auto& settings = ::nfs::race::SessionRaceSettings::Current();
    using TrackCodeLow = short __attribute__((may_alias));
    WriteBits(stream, *reinterpret_cast<const TrackCodeLow*>(&settings.trackCode), 16);
    WriteBits(stream, ::nfs::race::SessionRaceSettings::LowByte(settings.unk_4), 8);
    WriteBits(stream, ::nfs::race::SessionRaceSettings::LowByte(settings.lapCount), 8);

    void** cursor = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words)));
    while (cursor != Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words))) +
                         Global<const unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count)))) {
        void* const element = *cursor;
        void* const found = ::nfs::CodeAt<FindByKeyFn>(0x005d59f0u)(
            At<void*>(element,
                      0x4u),
                          reinterpret_cast<void*>(sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>()));
        if (found == nullptr) {
            break;
        }

        void* const owner =
            reinterpret_cast<VirtualAskFn*>(VtableOf(found)[2])(found);
        if (owner == nullptr) {
            ++cursor;
            continue;
        }
        void* const manager = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        void* const handle =
            reinterpret_cast<VirtualAskFn*>(VtableOf(element)[1])(element);
        void* const record =
            ::nfs::CodeAt<ResolveFn>(0x005e8b20u)(manager, handle);

        WriteBits(stream, static_cast<::nfs::frontend::OnlineRacer*>(owner)->field_1149, 8);
        WriteBits(stream, At<unsigned char>(record, 0x10u), 8);
        WriteBits(stream, At<unsigned char>(owner, 0x1170u), 8);
        WriteBits(stream, 0, 8);

        WriteWord(stream,
                  Bits(static_cast<float>(At<int>(record, 0x28u))));
        WriteWord(stream,
                  Bits(static_cast<float>(::nfs::Named<ReadValueFn>(&::nfs::sweep09::BlendByFlag_5ddec0)(Member(record, 0x14cu)))));

        if (At<int>(record, 0x28u) != 0) {
            WriteWord(stream,
                      Bits(static_cast<float>(::nfs::CodeAt<ReadIndexedFn>(0x005fffd0u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()),
                                       At<int>(record, 0xcu)))));
        } else {
            WriteWord(stream, 0u);
        }

        WriteWord(stream, Bits(static_cast<float>(
                              static_cast<const ::nfs::race::RacerInfo*>(record)->AverageSpeed())));
        WriteWord(stream, At<unsigned>(record, 0x100u));
        WriteWord(stream, At<unsigned>(record, 0x124u));
        WriteWord(stream, At<unsigned>(record, 0x128u));
        WriteWord(stream, At<unsigned>(owner, 0x1218u));
        WriteWord(stream, At<unsigned>(owner, 0x121cu));
        WriteWord(stream, 0u);
        WriteWord(stream, At<unsigned>(record, 0x108u));

        int kind = 0;
        switch (static_cast<::nfs::frontend::OnlineRacer*>(owner)->field_1144) {
            case 4:
                kind = 1;
                break;
            case 5:
                kind = 3;
                break;
            case 6:
                kind = 2;
                break;
            default:
                kind = 0;
                break;
        }
        WriteBits(stream, static_cast<unsigned char>(kind), 8);

        int mask = 0;
        for (unsigned slot = 0; slot < 16u; ++slot) {
            if (static_cast<::nfs::frontend::OnlineRacer*>(owner)->field_122c.halfwords[slot] != 0) {
                mask |= 1 << slot;
            }
        }
        WriteBits(stream, static_cast<short>(mask), 16);

        for (unsigned slot = 0; slot < 16u; ++slot) {
            const short word =
                static_cast<short>(static_cast<::nfs::frontend::OnlineRacer*>(owner)->field_122c.halfwords[slot]);
            if (static_cast<unsigned short>(word) != 0) {
                WriteBits(stream, word, 16);
            }
        }

        ++cursor;
    }

    // The bit counter lives at +0x400 of the stream object.
    const long double quotient =
        static_cast<long double>(reinterpret_cast<const BitStreamRecord*>(stream)->field_400) /
        static_cast<long double>(NFS_OBJ(bitsPerStreamByte));

    // The original keeps the quotient wide in st(0) and stores a narrowed copy
    // to compare against; the slot is what forces that rounding here.
    volatile float narrowedSlot = static_cast<float>(quotient);
    const float narrowed = narrowedSlot;

    long double whole = static_cast<long double>(static_cast<int>(quotient));
    if (whole < narrowed) {
        whole += 1.0f;
    }

    if (Global<void*>(NFS_AT(networkUseLobbies)) == nullptr) {
        return;
    }

    ::nfs::net::Base64Encoding::Encode(
        stream, static_cast<unsigned>(static_cast<int>(whole)), text, 0x400, 1);
    ::nfs::CodeAt<ReportFn>(0x0078b670u)(
        ::nfs::net::LobbyCore::Global(), text);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00741780, nfs::net::PackReport_741780);
NFS_DIAGNOSTIC_CODE(0x00741780, nfs::net::PackReport_741780);
