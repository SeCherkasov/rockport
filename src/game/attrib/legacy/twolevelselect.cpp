#include "game/frontend/garage/state_storage.h"
#include "core/hook.h"
#include "game/frontend/legacy/eastereggs.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "core/original_data/shared/objects.h"

#include <array>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib

// Original 0x007B2BD0: the seven groups and five rows are the jump tables
// at 0x007B2F40..0x007B2FD4. Row zero returns its stored hash. Rows 1..4
// read a word through one of 28 indexed accessors, all of which use the
// same lookup and default storage. An out-of-range selector returns zero.
//
// The group-four state check runs before row validation. Its special
// result releases the same local handle as the ordinary return.
//
// The original ignores incoming ECX and cleans its three stack arguments
// with RET 0xC. The local handle is 0x14 bytes. The original SEH frame
// supplies exceptional cleanup; ordinary exits explicitly release it.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// 0x0045A430, ours (attrib/handle.cpp, HandleRelease) -- CodeAt.  Thiscall, no
// stack arguments, bare `ret`.
using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);

// 0x005816B0 resolves the active vehicle's render-record index, compared
// against 0x34 for this special group.

// 0x006530A0, ours (frontend/callasmethodfourth.cpp,
// ForwardWithConst<0x653050u, 0x0u>) --
// CodeAt.  Thiscall, one stack argument, `ret 0x4`.  The object is the address
// 0x008F8408 itself, loaded as an immediate at 0x007B2DD1 rather than read out
// of a global.  The caller reads only the low byte (`test al,al`).
using ReadyFn = unsigned NFS_THISCALL(void* self, void* argument);

// The object that names the collection; its collection key is the word at +0x04.
constexpr auto kOwnerGlobal = NFS_DATA_LOCATION(carCustomizationStorage, 0x4);

constexpr unsigned kReadyArgument = 4u;

// The state 0x005816B0 must answer for the special arm to fire.
constexpr unsigned kSpecialState = 0x34u;

struct SelectionGroup {
    unsigned rowZero;
    std::array<unsigned, 4> attributeKeys;
};

constexpr std::array<SelectionGroup, 7> kSelectionGroups{{
    {0xad6a0504u, {0xf0c7c400u, 0x01e6ddf1u, 0x92378a0au, 0x16b700d6u}},
    {0xa1a5e9e5u, {0xe4af1260u, 0x70b14851u, 0x8e8b78e1u, 0xb4df5439u}},
    {0xad6a0504u, {0x37ea2169u, 0xe5650914u, 0xe321687du, 0xfb1ef23fu}},
    {0x98ed935eu, {0x1e823f0bu, 0x79c8d7e9u, 0xa1b53a33u, 0xf424c06du}},
    {0x7d0ac98fu, {0x512303afu, 0xdb8a8a1du, 0x4f56a655u, 0x85ab21dau}},
    {0x9e8f71adu, {0x0e141cdeu, 0x4d3b62f3u, 0xea7f3fe4u, 0xb6be1d52u}},
    {0x98ed935eu, {0x7f6e85a3u, 0xd810d2dcu, 0xa459ecefu, 0x8da087a4u}},
}};

unsigned ReadIndexedWord(const CollectionHandle& handle, unsigned key, int index) {
    const void* value = handle.ValuePointer(key, index);
    if (value == nullptr) {
        value = DefaultValuePtr(sizeof(unsigned));
    }
    return *static_cast<const unsigned*>(value);
}

inline void Release(CollectionHandle* handle) {
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(handle);
}

}  // namespace

unsigned NFS_THISCALL SelectValue_7b2bd0(void* /*self*/, unsigned group, unsigned row,
                                        int index) {
    // 0x007B2BE8..0x007B2BFC. The key is the word at +0x04 of the object the
    // global points at.
    CollectionHandle handle;
    CollectionHandle::BindFrontend(
        &handle, At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kOwnerGlobal)), 0x4));

    // The group-four state query precedes even an out-of-range row.
    if (group == 4 &&
        ::nfs::frontend::FindCarRenderRecordIndex(
            Global<void*>(NFS_LOCATION_ADDRESS(kOwnerGlobal))) == kSpecialState &&
        (::nfs::CodeAt<ReadyFn>(0x006530a0u)(
             ::nfs::frontend::CurrentEasterEggs(),
             reinterpret_cast<void*>(kReadyArgument)) &
         0xffu) != 0 &&
        row == 4 && index == 2) {
        // 0x007B2DE9. Its own epilogue, releasing the same handle.
        Release(&handle);
        return 0x0b95d4dfu;
    }

    unsigned answer = 0;
    if (group < kSelectionGroups.size()) {
        const auto& selection = kSelectionGroups[group];
        if (row == 0) {
            answer = selection.rowZero;
        } else if (row <= selection.attributeKeys.size()) {
            answer = ReadIndexedWord(handle, selection.attributeKeys[row - 1], index);
        }
    }

    // 0x007B2F17.
    Release(&handle);
    return answer;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007b2bd0, nfs::attrib::SelectValue_7b2bd0);
NFS_DIAGNOSTIC_CODE(0x007b2bd0, nfs::attrib::SelectValue_7b2bd0);
