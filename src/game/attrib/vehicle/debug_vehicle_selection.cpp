#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/database/current_database.h"
#include "game/attrib/vehicle/debugvehicleselection.h"

#include "core/hook.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/attribute_class.h"
#include "core/original_data/shared/objects.h"

// 0x0075EDE0, 251 bytes, thiscall, bare `ret` and no stack words -- `this` in
// ecx (`mov ebx,ecx` at 0x0075EDFB). One caller, 0x0075F010; it does not read
// eax.
//
// It fills the vector the object keeps at +0x1C (`add ebx,0x1c` at
// 0x0075EE1A, and everything below is called on that address) with one word
// taken from each collection of class 0x4A97EC8F that passes two tests.
//
// Room is made first: Class::CollectionCount (0x00453FC0) gives the count, and
// Reserve<Res_75da90> (0x0075DA90, ours since stl/vectorreserve.cpp) takes it.
// The vector is NOT emptied; the original only reserves.
//
// Then every collection key of the class is walked. Each one is bound into a
// local handle, and a handle that comes up with no base falls back on the
// shared 0x50-byte default, written back into the handle (0x0075EE68) before
// the record is read through it.
//
// Two tests, in the original's order:
//
//   * the word at +0x18 of the record must NOT equal the global at 0x0091DDBC
//     (`je` past the body at 0x0075EE7D);
//   * the handle's parent collection key must be 0xA6ABC921 (0x0075EE88).
//
// A collection that passes hands the word at +0x24 of its record to
// PushBack<Push_75ec00> (0x0075EC00, ours since stl/vectorinsert.cpp), which
// takes the value BY ADDRESS -- 0x0075EE96 builds the local for exactly that.
//
// Neither hash has a name in `python3 -m nfsre names`.
//
// The step to the next key is taken BEFORE the handle is released
// (0x0075EEA9 against 0x0075EEBC); that is the original's order and it is
// kept.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x008815C0, the
// fs:0 link and the trylevel writes at 0x0075EE54, 0x0075EE75 and 0x0075EEB4
// -- is not reproduced.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0075DA90 is Reserve<Res_75da90> and 0x0075EC00 is PushBack<Push_75ec00>,
// both file-local template instantiations of stl/, so both are reached by
// address and with CodeAt.
using ReserveFn = void NFS_THISCALL(void* vector, unsigned count);
using PushBackFn = void NFS_THISCALL(void* vector, const unsigned* value);

inline constexpr unsigned kClassKey = 0x4a97ec8fu;
inline constexpr unsigned kParentKey = 0xa6abc921u;

}  // namespace

void DebugVehicleSelection::ReserveForClass(void* into, void* described) {
    ::nfs::CodeAt<ReserveFn>(0x0075da90u)(
        into, static_cast<const Class*>(described)->CollectionCount());
}

void DebugVehicleSelection::AppendEligibleVehicle(
    void* into, CollectionHandle& handle) {
    void* base = reinterpret_cast<void*>(handle.base);
    if (base == nullptr) {
        base = DefaultValuePtr(0x50u);
        handle.base = reinterpret_cast<unsigned>(base);
    }

    if (At<unsigned>(base, 0x18) != NFS_OBJ(sharedNullGameKey) &&
        HandleGetParentCollectionKey(&handle) == kParentKey) {
        const unsigned word = At<unsigned>(base, 0x24);
        ::nfs::CodeAt<PushBackFn>(0x0075ec00u)(into, &word);
    }
}

unsigned NFS_THISCALL DebugVehicleSelection::SelectionSlot08(
        DebugVehicleSelection*, unsigned, unsigned) {
    return 1;
}

void NFS_THISCALL DebugVehicleSelection::InitializeSelectionList(
    DebugVehicleSelection* self) {
    void* const described = DatabaseFindClass(::nfs::attrib::CurrentDatabase(), kClassKey);
    unsigned key = ClassFirstCollectionKey(described);

    // This is the observed vector port, not a complete vector layout.
    void* const into = static_cast<unsigned char*>(static_cast<void*>(self)) + 0x1cu;
    ReserveForClass(into, described);

    while (key != 0u) {
        CollectionHandle handle;
        HandleInit(&handle, FindCollection(kClassKey, key), 0u, nullptr);

        AppendEligibleVehicle(into, handle);

        key = ClassNextCollectionKey(described, key);
        HandleRelease(&handle);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0075ede0, nfs::attrib::DebugVehicleSelection::InitializeSelectionList);
NFS_DIAGNOSTIC_CODE(0x0075ede0, nfs::attrib::DebugVehicleSelection::InitializeSelectionList);

NFS_BIND_CODE(0x00758ff0, nfs::attrib::DebugVehicleSelection::SelectionSlot08);
NFS_DIAGNOSTIC_CODE(0x00758ff0, nfs::attrib::DebugVehicleSelection::SelectionSlot08);
