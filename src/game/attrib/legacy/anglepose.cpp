#include "game/attrib/instances/attrib.h"
#include "game/camera/controllers/camera_transition_state.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/main_screen.h"
#include "game/attrib/original_data/objects.h"

// One body: the pass that takes two camera poses out of the database and puts
// them into the camera the object carries at +0x4C.
//
// The two poses are two collections, and their names are built at run time:
// 0x007A8F20 takes a prefix, appends whatever 0x007A1E70 answers, hashes the
// result case-insensitively and gives back the key.  The two prefixes are the
// only literals in the body -- 'angle_entry_' at 0x008B74A0 and 'angle_final_'
// at 0x008B74B0 -- and they are passed by their own addresses rather than by
// copies of the same bytes, which is how shapes3.cpp already reaches the same
// helper.
//
// Each key is bound to the frontend class by CollectionHandle::BindFrontend.
// The bind supplies the shared default record when the collection is absent.
// The record pointer is never null and needs no guard here. The record
// is 0x5C bytes -- the size that bind asks the default of.
//
// What comes out of the record goes to the camera in two calls, and both of
// them are ours as well:
//
//   0x0046B920  camera/gameplay.cpp, Store_46b920   -- the live pose
//   0x004770B0  CameraTransitionState::SeedFull -- the target pose
//
// Each call is given two three-word blocks built on the stack first.  Their
// shape is not the record's own order and is written out as the original
// builds it: the first block is {+0x3C, +0x54, +0x50} and the second is
// {+0x2C, +0x30, +0x34}.  Which of the three words moves as an integer and
// which through the coprocessor is the record's, not ours: +0x3C and +0x2C
// are `mov`, the four others are `fld`/`fstp`, and a float round trip is not
// an integer copy for a signalling NaN.  camera/gameplay.cpp keeps the same
// split in Copy_46b7a0 for the same reason.
//
// The guard in front of all this is an or: the byte at +0x58 of the object, or
// the argument.  Whichever let the body in, the byte is cleared on the way out
// -- before the two handles are released, and the handles are released in the
// reverse of the order they were bound, which is what the scope state word of
// the MSVC exception frame counts out.  That frame is not reproduced; the
// module is built -fno-exceptions and nothing here can throw.

namespace nfs::attrib {
namespace {

template <class T>
inline T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// The two three-word blocks the callees are handed.  The first word of each
// is copied as an integer and the two after it through the coprocessor, so
// the block is spelled with the types the record moves them with.
struct PoseBlock {
    unsigned word;
    float    first;
    float    second;
};

// 0x007A8F20 -- prefix in, collection key out.  Not restored; cdecl, one stack
// argument, bare `ret`.
using MakeKeyFn = unsigned(const char* prefix);


// camera/gameplay.cpp, Store_46b920.  Thiscall, four stack arguments,
// `ret 0x10`.
using StorePoseFn = void NFS_THISCALL(void* camera, const void* first,
                                      unsigned second, unsigned third,
                                      const void* fourth);

// The addresses are template parameters at their use sites for the reason
// bind.cpp gives: at -O3 GCC may clone a function on a constant argument and
// lose an indirect call made through one.
constexpr unsigned kMakeKey = 0x007a8f20u;
constexpr unsigned kStorePose = 0x0046b920u;

constexpr auto kEntryPrefix = NFS_DATA_LOCATION(rdata_008B74A0);
constexpr auto kFinalPrefix = NFS_DATA_LOCATION(rdata_008B74B0);

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The two blocks, built out of the record in the order the original builds
// them.
inline PoseBlock LeadingBlock(const void* record) {
    PoseBlock block;
    block.word = At<unsigned>(record, 0x3cu);
    block.first = At<float>(record, 0x54u);
    block.second = At<float>(record, 0x50u);
    return block;
}

inline PoseBlock TrailingBlock(const void* record) {
    PoseBlock block;
    block.word = At<unsigned>(record, 0x2cu);
    block.first = At<float>(record, 0x30u);
    block.second = At<float>(record, 0x34u);
    return block;
}

}  // namespace

// 0x007A94C0, thiscall, one stack argument, `ret 0x4`.
//
// The argument is read as a byte at 0x007A94EB and nothing else is taken off
// the stack; file/sweepgroupitems.cpp already reaches this address with
// CodeAt and a one-word argument, which is the same frame.
void NFS_THISCALL ApplyAnglePoses_7a94c0(void* self, unsigned char apply) {
    auto* const obj = static_cast<::nfs::frontend::GarageMainScreen*>(self);
    if (obj->posesPending == 0 && apply == 0) {
        return;
    }

    void* const camera = obj->poseController;

    CollectionHandle entry;
    CollectionHandle::BindFrontend(
        &entry, CodeAt<MakeKeyFn>(kMakeKey)(Literal(NFS_LOCATION_ADDRESS(kEntryPrefix))));
    {
        const void* const record = reinterpret_cast<const void*>(entry.base);
        const PoseBlock leading = LeadingBlock(record);
        const PoseBlock trailing = TrailingBlock(record);
        CodeAt<StorePoseFn>(kStorePose)(camera, &leading,
                                        At<unsigned>(record, 0x44u),
                                        At<unsigned>(record, 0x24u), &trailing);
    }

    CollectionHandle final_pose;
    CollectionHandle::BindFrontend(
        &final_pose, CodeAt<MakeKeyFn>(kMakeKey)(Literal(NFS_LOCATION_ADDRESS(kFinalPrefix))));
    {
        const void* const record =
            reinterpret_cast<const void*>(final_pose.base);
        const PoseBlock leading = LeadingBlock(record);
        const PoseBlock trailing = TrailingBlock(record);
        ::nfs::camera::SeedCameraTransitionState(
            static_cast<::nfs::camera::CameraTransitionState*>(camera),
            reinterpret_cast<const float*>(&leading),
            At<unsigned>(record, 0x44u), At<unsigned>(record, 0x24u),
            reinterpret_cast<const float*>(&trailing),
            At<unsigned>(record, 0x20u), At<unsigned>(record, 0x1cu),
            At<unsigned>(record, 0x48u));
    }

    obj->posesPending = 0;

    HandleRelease(&final_pose);
    HandleRelease(&entry);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007a94c0, nfs::attrib::ApplyAnglePoses_7a94c0);
NFS_DIAGNOSTIC_CODE(0x007a94c0, nfs::attrib::ApplyAnglePoses_7a94c0);
