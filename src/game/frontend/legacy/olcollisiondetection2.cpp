#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/settings/online_match_settings_rows.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend



// The Draw members of two online race options (reference map,
// unassigned_04.obj): OL_CollisionDetection and OL_PerformanceMatching,
// and a numeric option of the same table 0x008B7670 (slot 3).
// Belongs next to frontend/olcollisiondetection.cpp.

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

// 0x00515C00 -- FEngSetLanguageHash, cdecl `ret`, two words.
using OptionSetHashFn = void(void* object, unsigned hash);

// On/off hash (0x417B2604 / 0x70DFE5C2, `neg; sbb; and; add`) from the
// byte `flag` of the options at [0x0091CF90] on +0x30, then the title
// hash on +0x2C.
inline void DrawToggle(void* self, unsigned flag, unsigned title) {
    const unsigned char on =
        At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), flag);
    const unsigned hash = on != 0 ? 0x417b2604u : 0x70dfe5c2u;
    ::nfs::Named<OptionSetHashFn>(&::nfs::frontend::PublishField_515c00)(At<void*>(self, 0x30), hash);
    ::nfs::Named<OptionSetHashFn>(&::nfs::frontend::PublishField_515c00)(At<void*>(self, 0x2c),
                                                title);
}

}  // namespace

// 0x007ABCA0, 59 bytes. OL_CollisionDetection::Draw: flag +0x143, title
// 0x7712E575. Thiscall, `ret`.
void NFS_THISCALL DrawCollisions_7abca0(void* self) {
    DrawToggle(self, 0x143, 0x7712e575u);
}

// 0x007ABD60, 59 bytes. OL_PerformanceMatching::Draw: flag +0x15F, title
// 0x711179F7. Thiscall, `ret`.
void NFS_THISCALL DrawPerformance_7abd60(void* self) {
    DrawToggle(self, 0x15f, 0x711179f7u);
}

// 0x00515D70 -- FEPrintf, cdecl, variadic: the string object, the format.
using OptionPrintFn = int(void* object, const char* format, ...);

// 0x007ABBE0, 50 bytes, slot 3 of 0x008B7670. Title hash 0xB755F08B on
// +0x2C, then the byte +0x138 of the options at [0x0091CF90] printed with
// "%d" (0x0089D764) into +0x30. Thiscall, `ret`.
void NFS_THISCALL DrawNumber_7abbe0(void* self) {
    auto* const numPlayers = static_cast<::nfs::frontend::OL_NumPlayers*>(self);
    ::nfs::Named<OptionSetHashFn>(&::nfs::frontend::PublishField_515c00)(numPlayers->widget.primaryElement,
                                                0xb755f08bu);
    const int value = At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x138);
    ::nfs::frontend::FEString::Format(
        numPlayers->widget.secondaryElement, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        value);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007abca0, nfs::frontend::DrawCollisions_7abca0);
NFS_DIAGNOSTIC_CODE(0x007abca0, nfs::frontend::DrawCollisions_7abca0);
NFS_BIND_CODE(0x007abd60, nfs::frontend::DrawPerformance_7abd60);
NFS_DIAGNOSTIC_CODE(0x007abd60, nfs::frontend::DrawPerformance_7abd60);
NFS_BIND_CODE(0x007abbe0, nfs::frontend::DrawNumber_7abbe0);
NFS_DIAGNOSTIC_CODE(0x007abbe0, nfs::frontend::DrawNumber_7abbe0);
