// 0x0058A0D0 -- the wider brother of 0x0058A5F0: the same keyed record, judged
// by its own flag word instead of by one byte.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/flow/availability_override.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib

namespace nfs::attrib {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0051E1A0 -- thiscall, three stack arguments, `ret 0xC`: a handle bound to
// the collection a key names. Ours (attrib/bind.cpp).

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments. Ours.
using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);

// 0x005816B0 resolves this record's render index; this body compares the
// unsigned result against the table below.

// The flag word is read as two halves, and the high half decides whether it is
// read at all: nothing below happens unless one of bits 16..19 stands.
constexpr unsigned kHighUsed = 0x000f0000u;
constexpr unsigned kByKind = 0x0007u;
constexpr unsigned kByIdentifier = 0x0008u;

}  // namespace

// ---------------------------------------------------------------------------
// 0x0058A0D0, cdecl with three stack arguments, bare `ret`, the answer in al.
//
// As with 0x0058A5F0, the first argument is read by nothing on any path: the
// frame slots the body touches are the second and the third. The caller at
// 0x0058A55C pushes its own flag word into the first all the same.
//
// The third argument picks which of the two session objects the table is taken
// from, and anything outside 0..1 leaves the original with a null table -- the
// `xor edx,edx` at 0x0058A110 and the read of [edx] one instruction later. The
// same is true of an identifier the table does not hold: the entry pointer is
// zeroed at 0x0058A133 and its key read from address 4. Both barriers below
// keep those dereferences where the original put them instead of letting -O3
// fold the branches that prove them.
//
// The base answer is the one 0x0058A5F0 gives whole: the byte at +0x59 of the
// record the handle stands on measured against the session's level, with the
// flag byte at 0x00926124 folded in on top. What this body adds is two further
// readings of the record's flag word, and only one of them ever runs:
//
//   * bits 0..2 up -- 0x005816B0 is asked what kind the record is, and ten of
//     the seventy kinds it can answer raise the base answer to one. The other
//     sixty leave it as it stands;
//   * bit 3 up -- the record's own identifier is looked up among twenty-nine,
//     and each of them names its own question. Fourteen of them ask whether
//     the session's level is at or below a number of their own, from one up to
//     fourteen; ten ask whether the byte at 0x008F8718 stands; and the last
//     five ask a single bit of the session's switch word. An identifier that
//     is none of the twenty-nine answers no, and so does a record whose high
//     half is empty -- the base answer is what comes back then.
//
// The SEH frame at the head (`push -1; push 0x8723C8; mov eax,fs:0x0`) is not
// reproduced: the module is built with -fno-exceptions, and its one funclet
// releases the handle that every way out below releases by hand.
// ---------------------------------------------------------------------------
unsigned char JudgeKeyedRecord_58a0d0([[maybe_unused]] unsigned unused,
                                      unsigned identifier, int which) {
    const auto shortcut =
        static_cast<const volatile unsigned char&>(::nfs::frontend::ContentAvailabilityOverride::Byte());
    const frontend::FEPlayerCarDB* table = nullptr;
    if (which >= 0 && which < 2) {
        const auto* const database = frontend::cFrontendDatabase::Current();
        table = UserProfile::CarDatabaseAt(
            which == 0 ? database->userProfile : database->secondaryProfile);
    }

    auto* const record =
        ::nfs::Opaque(frontend::FEPlayerCarDB::LookupRecord(::nfs::Opaque(table), identifier));
    const unsigned key = record->unk_04;

    CollectionHandle handle;
    CollectionHandle::BindFrontend(&handle, key);

    // The session object is read again after the bind, because the bind is
    // free to move it.
    const auto& career = frontend::cFrontendDatabase::Current()->userProfile->career;
    const unsigned char level = career.field_8;
    const unsigned char held = reinterpret_cast<const unsigned char*>(handle.base)[0x59];

    const unsigned flags = record->mask;
    const unsigned char base =
        static_cast<unsigned char>(shortcut | (held >= level ? 1u : 0u));

    if ((flags & kHighUsed) != 0u && (flags & kByKind) != 0u) {
        unsigned char answer = base;
        switch (::nfs::frontend::FindCarRenderRecordIndex(record)) {
        case 5:
        case 6:
        case 8:
        case 23:
        case 24:
        case 47:
        case 62:
        case 67:
        case 68:
        case 74:
            answer = 1u;
            break;
        default:
            break;
        }
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
        return answer;
    }

    if ((flags & kHighUsed) == 0u || (flags & kByIdentifier) == 0u) {
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
        return base;
    }

    bool opened = false;
    switch (record->key) {
    // Fourteen identifiers, each carrying the highest level it is open at.
    case 0x0000965fu: opened = level <= 0x1u; break;
    case 0x00009660u: opened = level <= 0x2u; break;
    case 0x00009661u: opened = level <= 0x3u; break;
    case 0x00009662u: opened = level <= 0x4u; break;
    case 0x00009663u: opened = level <= 0x5u; break;
    case 0x00009664u: opened = level <= 0x6u; break;
    case 0x00009665u: opened = level <= 0x7u; break;
    case 0x00009666u: opened = level <= 0x8u; break;
    case 0x0013624eu: opened = level <= 0x9u; break;
    case 0x0013624fu: opened = level <= 0xau; break;
    case 0x00136250u: opened = level <= 0xbu; break;
    case 0x00136251u: opened = level <= 0xcu; break;
    case 0x00136252u: opened = level <= 0xdu; break;
    case 0x00136253u: opened = level <= 0xeu; break;

    // Ten that stand or fall with one byte of their own.
    case 0x02d642b8u:
    case 0x03d3401au:
    case 0x03d8a6d1u:
    case 0x363a1feau:
    case 0x54653c71u:
    case 0x54655133u:
    case 0x582f21d9u:
    case 0x634d1bd2u:
    case 0xe1075862u:
    case 0xe115ead0u:
        opened = Global<unsigned char>(NFS_AT(data_008F8718)) != 0u;
        break;

    // Five that ask the session's own switch word.
    case 0x2cf370f0u:
    case 0x03a94520u:
        opened = ((career.field_4 >> 14) & 1u) != 0u;
        break;
    case 0x34498eb2u:
        opened = ((career.field_4 >> 18) & 1u) != 0u;
        break;
    case 0xcb6aaf2fu:
        opened = ((career.field_4 >> 15) & 1u) != 0u;
        break;
    case 0x2cf385b2u:
        opened = (reinterpret_cast<const unsigned char*>(&career.field_4)[2] & 1u) != 0u;
        break;

    default:
        break;
    }

    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    return opened ? 1u : 0u;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0058a0d0, nfs::attrib::JudgeKeyedRecord_58a0d0);
NFS_DIAGNOSTIC_CODE(0x0058a0d0, nfs::attrib::JudgeKeyedRecord_58a0d0);
