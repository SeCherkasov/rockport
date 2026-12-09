#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "game/containers/record_sequence32.h"
#include "core/original.h"
#include "game/attrib/legacy/goalfactory.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL Construct_43f120(void* self);;
using Construct_43f120Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// StaggerFollowFormation_StaggerFollowFormation, zAI.obj.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// One entry as 0x004393F0 takes it: eight words, appended by pointer.
struct Entry {
    float value[6];  // +0x00 .. +0x14
    int index;       // +0x18
    unsigned tag;    // +0x1C, read out of 0x0091DDBC on every append
};

// What a table row says. `tag` is not here because the original reads it
// fresh from the global before each append rather than once for the table.
struct Row {
    float value[6];
    int index;
};

// 0x0043F120 -- the base constructor, thiscall and no arguments of its own.
using BaseFn = void* NFS_THISCALL (void* self);

// 0x004393F0 -- push_back over thirty-two byte elements. It ends `ret 0x4`,
// so the value travels by pointer and the callee clears it.

// The shared tail of all three: stamp the vtable, append the rows, write the
// count and clear the byte. Written once because the three differ in nothing
// else; the original has it three times because MSVC inlined the entry
// constructor into each.
void* BuildEntryTable(void* self, unsigned vtable, const Row* rows,
                      int count) {
    ::nfs::Named<::nfs::attrib::Construct_43f120Fn>(&::nfs::attrib::Construct_43f120)(self);

    At<unsigned>(self, 0x0) = vtable;
    void* const list = static_cast<unsigned char*>(self) + 0x10;

    for (int i = 0; i < count; ++i) {
        Entry entry;
        entry.value[0] = rows[i].value[0];
        entry.value[1] = rows[i].value[1];
        entry.value[2] = rows[i].value[2];
        entry.value[3] = rows[i].value[3];
        entry.value[4] = rows[i].value[4];
        entry.value[5] = rows[i].value[5];
        entry.index = rows[i].index;
        entry.tag = Global<const unsigned>(NFS_AT(sharedNullGameKey));
        static_cast<::nfs::containers::RecordSequence32*>(list)->Append(&entry);
    }

    At<int>(self, 0x4) = count;
    At<unsigned char>(self, 0xc) = 0;
    return self;
}

const Row kRows43fb00[6] = {
    {{0.0f, 0.0f, -13.0f, 0.0f, 0.0f, 0.0f}, 1},
    {{0.0f, 0.0f, 13.0f, 0.0f, 0.0f, 0.0f}, 1},
    {{3.5f, 0.0f, -13.0f, 0.0f, 0.0f, 0.0f}, 2},
    {{-3.5f, 0.0f, 13.0f, 0.0f, 0.0f, 0.0f}, 2},
    {{-3.5f, 0.0f, -13.0f, 0.0f, 0.0f, 0.0f}, 3},
    {{3.5f, 0.0f, 13.0f, 0.0f, 0.0f, 0.0f}, 3},
};

}  // namespace

// 0x0043FB00. Six entries, vtable 0x00892F5C.
void* NFS_THISCALL StaggerFollowFormation_StaggerFollowFormation(void* self, unsigned) {
    return BuildEntryTable(self, NFS_AT(rdata_00892F34, 0x28), kRows43fb00, 6);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0043fb00, nfs::attrib::StaggerFollowFormation_StaggerFollowFormation);
NFS_DIAGNOSTIC_CODE(0x0043fb00, nfs::attrib::StaggerFollowFormation_StaggerFollowFormation);
