#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep22 {
int NFS_THISCALL FEPlayerCarDB_ForAllCareerRecordsSum(void* self, void* visitor);
}  // namespace nfs::sweep22



// SumBankAndQuery, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00580F40 -- thiscall, one stack argument, `ret 4`.
using QueryFn = int NFS_THISCALL(void* self, void* probe);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00590430 -- add up one of the two eight-entry banks of counters and hand
// back the total plus what the query answers.
//
// thiscall, one stack argument, `ret 4`. The argument is a byte-wide flag that
// picks the bank: non-zero takes the eight words at 0x8CA8..0x8CB6, zero takes
// the eight at 0x8CB8..0x8CC6. Both banks are summed from the top down, and
// the sum is kept in a sixteen-bit register: it wraps at 0x10000 before it is
// widened, so the accumulator here is sixteen bits too.
//
// The query at 0x00580F40 is handed the address of an eight-byte temporary
// holding the constant 0x008A0720 and the same flag. It is the temporary this
// body's exception frame exists to unwind; nothing reads it back here.
// ---------------------------------------------------------------------------
int NFS_THISCALL SumBankAndQuery_590430(void* self, int pick) {
    auto* const feplayercardb = static_cast<FEPlayerCarDB*>(self);
    const unsigned char flag = static_cast<unsigned char>(pick);

    unsigned short total;
    if (flag != 0) {
        total = feplayercardb->field_8cb6;
        total = static_cast<unsigned short>(total + feplayercardb->field_8cb4);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cb2);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cb0);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cae);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cac);
        total = static_cast<unsigned short>(total + feplayercardb->field_8caa);
        total = static_cast<unsigned short>(total + feplayercardb->field_8ca8);
    } else {
        total = feplayercardb->field_8cc6;
        total = static_cast<unsigned short>(total + feplayercardb->field_8cc4);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cc2);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cc0);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cbe);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cbc);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cba);
        total = static_cast<unsigned short>(total + feplayercardb->field_8cb8);
    }

    unsigned char probe[8];
    At<unsigned>(probe, 0x00) = NFS_AT(rdata_008A071C, 0x4);
    At<unsigned char>(probe, 0x04) = flag;

    const int answer = ::nfs::Named<QueryFn>(&::nfs::sweep22::FEPlayerCarDB_ForAllCareerRecordsSum)(self, probe);
    return answer + static_cast<int>(static_cast<unsigned>(total));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00590430, nfs::frontend::SumBankAndQuery_590430);
NFS_DIAGNOSTIC_CODE(0x00590430, nfs::frontend::SumBankAndQuery_590430);
