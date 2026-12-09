#include "core/field.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/fepackage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008b761c.h"
#include "game/frontend/legacy/mo_ol_privateroom.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend
namespace nfs::sweep09 {
}  // namespace nfs::sweep09



// Draw, Notify, EA library unit 03.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AB9B0, 59 bytes. Draw of an options entry: labels the text object
// at +0x30 with 0x70E01038 when the byte +0x173 of the settings at
// 0x0091CF90 is set and 0x417B25E4 otherwise (neg/sbb/and/add at
// 0x007AB9C1), and the one at +0x2C with 0x95684A90, both through
// FEngSetLanguageHash (0x00515C00, cdecl, two words). thiscall, ret.
using SetLabel7ab9b0Fn = void(void* object, unsigned hash);

void NFS_THISCALL Draw_7ab9b0(void* self) {
    auto* const mo_ol_private_room = static_cast<::nfs::frontend::MO_OL_PrivateRoom*>(self);
    const bool set =
        At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x173) != 0u;
    ::nfs::Named<SetLabel7ab9b0Fn>(&::nfs::frontend::PublishField_515c00)(mo_ol_private_room->field_30,
                                          set ? 0x70e01038u : 0x417b25e4u);
    ::nfs::Named<SetLabel7ab9b0Fn>(&::nfs::frontend::PublishField_515c00)(mo_ol_private_room->field_2c,
                                          0x95684a90u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {// 0x00515C00 FEngSetLanguageHash -- cdecl, two stack words.
using SetHash7a93e0Fn = void(void* object, unsigned hash);
}  // namespace

namespace {// 0x007AADE0 -- thiscall, bare `ret`.
using Plain7ab370Fn = void NFS_THISCALL(void* self);
// 0x00514D10 FEngSetScript -- cdecl, three stack words.
// 0x00524920 FEngSetScript by name -- cdecl, four stack words.
}  // namespace

// 0x007ABA60, 186 bytes. When [0x0091CF90]+0x168 is -1: starts script
// 0x7AB5521A on +0x2C and +0x30, script 0x0016A259 on objects 0x7BCD6704
// and 0x7C51B6D7 of package "..." (0x008B7658), clears +0x141 and calls
// its own slot +0x20. Then sets hash 0xFD85BCB4 on +0x2C and, by +0x141,
// 0x66CF56AE or 0x0E1F1271 on +0x30. thiscall, bare `ret`.
void NFS_THISCALL Draw_7aba60(void* self) {
    auto* const room = static_cast<::nfs::frontend::Class_008B761C*>(self);
    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x168) == -1) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(room->field_2c), 0x7ab5521au, 1);
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(room->field_30), 0x7ab5521au, 1);
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7658)), 0x7bcd6704u, 0x0016a259u, 1);
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7658)), 0x7c51b6d7u, 0x0016a259u, 1);
        At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x141) = 0;
        Slot<Plain7ab370Fn>(self, 0x20)(self);
    }
    ::nfs::Named<SetHash7a93e0Fn>(&::nfs::frontend::PublishField_515c00)(room->field_2c,
                                                0xfd85bcb4u);
    if (At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x141) != 0) {
        ::nfs::Named<SetHash7a93e0Fn>(&::nfs::frontend::PublishField_515c00)(room->field_30,
                                                    0x66cf56aeu);
    } else {
        ::nfs::Named<SetHash7a93e0Fn>(&::nfs::frontend::PublishField_515c00)(room->field_30,
                                                    0x0e1f1271u);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ab9b0, nfs::frontend::Draw_7ab9b0);
NFS_DIAGNOSTIC_CODE(0x007ab9b0, nfs::frontend::Draw_7ab9b0);
NFS_BIND_CODE(0x007aba60, nfs::frontend::Draw_7aba60);
NFS_DIAGNOSTIC_CODE(0x007aba60, nfs::frontend::Draw_7aba60);
