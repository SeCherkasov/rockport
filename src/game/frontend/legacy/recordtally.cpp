#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/highscoresdatabase.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL TopEvadedPursuitDetail_GeneratePursuitID(void* self);
}  // namespace nfs::frontend



// 0x00580170, 987 bytes -- one racer's record folded into the running tally of
// a session: sixteen sums, ten bests and, when the record is good enough, one
// row inserted into a five-row table.
//
// thiscall with four stack words and `ret 0x10`. The first is the record, the
// second the tag that says whose record it is, and the last two are two more
// numbers the caller has already worked out; both take part in the bests and
// both end up in the row.
//
// Every number of the record arrives through its own slot of a real table --
// `mov eax,[ebx]; mov ecx,ebx; call [eax+OFF]` -- and the original asks the
// same slot twice wherever a best is taken: once to compare and once to store.
// That is written out here as two calls, because that is what the table sees.
//
// Slot +0x18 is the only one that does not answer an integer: it leaves a
// value on the register stack, which the original multiplies by 4000, raises
// by a half and hands to `_ftol`. Three of those conversions stand in the body
// and each is written where it stands.
//
// Slot +0x74 is the refusal: a record that answers yes to it contributes
// nothing at all, and only the tag at +0xBD4 -- written before the question is
// asked -- survives.
//
// The table is five rows of 0x38 bytes at +0xA2C, kept in order by the third
// stack word, which lives at +0x10 of a row. The search walks the five rows
// looking for the first one the new number beats; rows from the fourth down to
// the one found are moved one place along with a single `rep movs DWORD` of
// fourteen words, and the row that opens up is filled. Five means the record
// beat nothing and the table is left alone.
//
// The original folds the address of one of those fields into the index --
// `add edi,0x2f; imul edi,edi,0x38` is the row's +0x1C, since 0x2F * 0x38 is
// 0xA48 -- and that is the same field the plain form names here.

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

float Constant(unsigned address) { return Global<const float>(address); }

constexpr auto kThousands = NFS_DATA_LOCATION(sharedFloat4000);  // 4000.0f
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);       // 0.5f

// The five rows and their stride.
constexpr unsigned kRows = 0x00000a2cu;
constexpr unsigned kStride = 0x38u;

// 0x0056E840, ours -- frontend/renderpools.cpp. thiscall, no stack words; the
// object is the row itself, and it writes the row's name into its first bytes.
using NameFn = void NFS_THISCALL(void* row);


// A real table: two dereferences, and the object goes in ecx.
inline void* SlotOf(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<void**>(table + offset);
}

inline int Ask(void* object, unsigned offset) {
    return reinterpret_cast<int NFS_THISCALL (*)(void*)>(SlotOf(object,
                                                                offset))(
        object);
}

inline unsigned char AskByte(void* object, unsigned offset) {
    return reinterpret_cast<unsigned char NFS_THISCALL (*)(void*)>(
        SlotOf(object, offset))(object);
}

// Slot +0x18 answers on the register stack, so the answer is taken at its own
// width and only narrowed by `_ftol`.
inline int AskTicks(void* record) {
    const long double measure =
        reinterpret_cast<long double NFS_THISCALL (*)(void*)>(
            SlotOf(record, 0x18))(record);
    return ::nfs::math::IntegerConversion::ToInt32(measure * Constant(NFS_LOCATION_ADDRESS(kThousands)) +
                              Constant(NFS_LOCATION_ADDRESS(kHalf)));
}

unsigned char* Row(void* self, int index) {
    return static_cast<unsigned char*>(self) + kRows +
           static_cast<unsigned>(index) * kStride;
}

}  // namespace

void NFS_THISCALL HighScoresDatabase_CommitPursuitInfo(void* self, void* record, int tag, int third,
                               int fourth) {
    auto* const database = static_cast<HighScoresDatabase*>(self);
    database->field_bd4 = tag;

    const int laps = Ask(record, 0xe0);
    if (AskByte(record, 0x74) != 0) {
        return;
    }

    database->field_bc4 += Ask(record, 0xc4);
    database->field_bc0 += Ask(record, 0xc0);
    database->field_bd0 += Ask(record, 0xb0);
    database->field_bb4 += Ask(record, 0xa8);
    database->field_bbc += Ask(record, 0xbc);
    database->field_bc8 += Ask(record, 0xc8);
    database->field_bb8 += Ask(record, 0xb4);
    database->field_bcc += Ask(record, 0xac);
    database->field_b44 += AskTicks(record);
    database->field_b48 += Ask(record, 0xa0);
    database->field_b4c += Ask(record, 0x94);
    database->field_b50 += Ask(record, 0x98);
    database->field_b54 += Ask(record, 0xb8);
    database->field_b58 += Ask(record, 0xa4);
    database->field_b5c += Ask(record, 0x10);
    database->field_b60 += laps;

    // 0x005802A7: the standing best is read before the slot is asked, unlike
    // the nine that follow it.
    const int standing = database->field_b68;
    if (AskTicks(record) > standing) {
        database->field_b68 = AskTicks(record);
        database->field_b64 = tag;
    }
    if (Ask(record, 0xa0) > database->field_b70) {
        database->field_b70 = Ask(record, 0xa0);
        database->field_b6c = tag;
    }
    if (Ask(record, 0x94) > database->field_b78) {
        database->field_b78 = Ask(record, 0x94);
        database->field_b74 = tag;
    }
    if (Ask(record, 0x98) > database->field_b80) {
        database->field_b80 = Ask(record, 0x98);
        database->field_b7c = tag;
    }
    if (Ask(record, 0xb8) > database->field_b88) {
        database->field_b88 = Ask(record, 0xb8);
        database->field_b84 = tag;
    }
    if (Ask(record, 0xa4) > database->field_b90) {
        database->field_b90 = Ask(record, 0xa4);
        database->field_b8c = tag;
    }
    if (Ask(record, 0x10) > database->field_b98) {
        database->field_b98 = Ask(record, 0x10);
        database->field_b94 = tag;
    }
    if (fourth > database->field_ba8) {
        database->field_ba8 = fourth;
        database->field_ba4 = tag;
    }
    if (laps > database->field_ba0) {
        database->field_ba0 = laps;
        database->field_b9c = tag;
    }
    if (third > database->field_bb0) {
        database->field_bb0 = third;
        database->field_bac = tag;
    }

    // 0x0058041F: the first row the new number beats, five when there is none.
    int found = 5;
    for (int index = 0; index < 5; ++index) {
        if (third > At<int>(Row(self, index), 0x10)) {
            found = index;
            break;
        }
    }

    for (int index = 4; index > found && index > 0; --index) {
        ::nfs::CopyWords(Row(self, index), Row(self, index - 1), 0xe);
    }

    if (found == 5) {
        return;
    }

    unsigned char* const row = Row(self, found);
    ::nfs::Named<NameFn>(&::nfs::frontend::TopEvadedPursuitDetail_GeneratePursuitID)(row);
    At<int>(row, 0x10) = third;
    At<int>(row, 0xc) = tag;
    At<int>(row, 0x14) = AskTicks(record);
    At<int>(row, 0x18) = Ask(record, 0xa0);
    At<int>(row, 0x1c) = Ask(record, 0x94);
    At<int>(row, 0x20) = Ask(record, 0x98);
    At<int>(row, 0x34) = Ask(record, 0x10);
    At<int>(row, 0x30) = fourth;
    At<int>(row, 0x24) = Ask(record, 0xa4);
    At<int>(row, 0x28) = Ask(record, 0xb8);
    At<int>(row, 0x2c) = laps;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00580170, nfs::frontend::HighScoresDatabase_CommitPursuitInfo);
NFS_DIAGNOSTIC_CODE(0x00580170, nfs::frontend::HighScoresDatabase_CommitPursuitInfo);

namespace nfs::frontend {

void NFS_THISCALL CommitUserProfilePursuitInfo(void* profile, void* record, int tag, int third, int fourth) {
    HighScoresDatabase_CommitPursuitInfo(static_cast<char*>(profile) + 0x90e0, record,
                                          tag, third, fourth);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058fd00, nfs::frontend::CommitUserProfilePursuitInfo);
NFS_DIAGNOSTIC_CODE(0x0058fd00, nfs::frontend::CommitUserProfilePursuitInfo);
