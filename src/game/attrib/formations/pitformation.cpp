// 0x0043FE90 -- PitFormation::PitFormation, the sibling of the goal shape in
// aigoalram.cpp: the same base at 0x0043F120, the same vector of 32-byte
// records at +0x10 and the same 0x004393F0 pushing them.
//
// thiscall, one stack argument, `ret 0x4` at 0x0043FFE7; the answer in eax is
// `this` (`mov eax,esi` at 0x0043FFD9). The argument is never read: the body
// touches nothing above its own frame, and after the first record is built
// the original reuses those very slots as scratch space.
//
// Where the ram goal computes its offsets from two attributes, this one has
// none: all twelve words are immediates, and the two records are mirrors of
// each other across the first axis. Each is
//
//   +0x00  float[3]   the offset -- {+-4, 0, -2.7}
//   +0x0C  float[3]   the reach  -- {-+10, 0, -2.7}
//   +0x18  unsigned   mode, 1 in both     (ebx at 0x0043FF44, 0x0043FFC5)
//   +0x1C  unsigned   hash of "AIGoalPit" (0x0043FEF9, 0x0043FF82)
//
// The original hashes the same literal once per record rather than once per
// constructor, and that is transcribed as it stands.
//
// The C++ exception frame (0x0043FE90..0x0043FEA4, the state word at
// 0x0043FEBB and the unregistration at 0x0043FFDC) is unwind bookkeeping for
// the two records built in place; the module is built -fno-exceptions.

#include "core/hook.h"
#include "game/containers/record_sequence32.h"
#include "core/original.h"
#include "game/attrib/legacy/goalfactory.h"
#include "game/attrib/formations/pitformation.h"
#include "game/attrib/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void* NFS_THISCALL Construct_43f120(void* self);
}  // namespace nfs::attrib



namespace nfs::attrib {
namespace {

constexpr auto kVtable = NFS_DATA_LOCATION(rdata_00892F34, 0x3c);

// 'AIGoalPit', 0x00892F84.
const char* const kGoalName = reinterpret_cast<const char*>(NFS_AT(rdata_00892F84));

using BaseConstructFn = void* NFS_THISCALL(void*);
using HashTextFn      = unsigned(const char*);

// The 32-byte element of the vector at +0x10, as aigoalram.cpp names it.
struct GoalPoint {
    float    offset[3];  // +0x00
    float    reach[3];   // +0x0C
    unsigned mode;       // +0x18
    unsigned name;       // +0x1C
};
static_assert(sizeof(GoalPoint) == 0x20, "the vector's stride is 0x20");

void PushPoint(void* self, const GoalPoint& point) {
    reinterpret_cast<::nfs::containers::RecordSequence32*>(
        static_cast<unsigned char*>(self) + 0x10)->Append(&point);
}

}  // namespace

void* NFS_THISCALL PitFormation_PitFormation(void* self, void* provider) {
    auto* const pit_formation = static_cast<::nfs::attrib::PitFormation*>(self);
    // 0x0043FEB1. The base leaves the vector at +0x10 empty and its own table
    // at +0x00; this body overwrites the table at 0x0043FEC3.
    ::nfs::Named<BaseConstructFn>(&::nfs::attrib::Construct_43f120)(self);
    pit_formation->field_0 = NFS_LOCATION_ADDRESS(kVtable);

    static_cast<void>(provider);  // never read; see the header note

    // First record. 0x0043FEB6..0x0043FF48 -- the left-hand side.
    {
        GoalPoint point;
        point.offset[0] = 4.0f;
        point.offset[1] = 0.0f;
        point.offset[2] = -2.7f;
        point.reach[0]  = -10.0f;
        point.reach[1]  = 0.0f;
        point.reach[2]  = -2.7f;
        point.mode = 1;
        point.name = ::nfs::Named<HashTextFn>(&::nfs::HashString)(kGoalName);
        PushPoint(self, point);
    }

    // Second record. 0x0043FF4D..0x0043FFC9 -- the mirror of the first.
    {
        GoalPoint point;
        point.offset[0] = -4.0f;
        point.offset[1] = 0.0f;
        point.offset[2] = -2.7f;
        point.reach[0]  = 10.0f;
        point.reach[1]  = 0.0f;
        point.reach[2]  = -2.7f;
        point.mode = 1;
        point.name = ::nfs::Named<HashTextFn>(&::nfs::HashString)(kGoalName);
        PushPoint(self, point);
    }

    // 0x0043FFD2. The base left 1, 1 and 0 in the three below +0x10; this
    // shape overwrites the first and the last and leaves +0x08 alone.
    pit_formation->field_4 = 1;
    pit_formation->field_c = 1;
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0043fe90, nfs::attrib::PitFormation_PitFormation);
NFS_DIAGNOSTIC_CODE(0x0043fe90, nfs::attrib::PitFormation_PitFormation);
