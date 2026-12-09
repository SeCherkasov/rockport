#pragma once
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/garage/garage_selection_detail.h"
#include "game/frontend/widgets/heat_level_meter.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"

namespace nfs::frontend {
void NFS_THISCALL OpenNameEntry_7ad730(void*, void*);
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
bool NFS_THISCALL NameExists_516b50(void*, const char*);
unsigned FindOrFallback(unsigned);
int NFS_THISCALL Attribute_581730(void*);
long long NFS_THISCALL ScaledAttribute_581760(void*);
unsigned NFS_THISCALL BothHalves_56f180(void*, unsigned);
unsigned NFS_THISCALL CountMatches_576f10(void*, unsigned, unsigned);
unsigned NFS_THISCALL MakerLogo_591330(void*);
unsigned NFS_THISCALL SecondaryLogo_591240(void*);
unsigned NFS_THISCALL WeighInfractions_581cb0(void*);
void ClearSubtree(void*);
void MarkSubtree(void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void SetField24_515b90(void*, unsigned);
void* NFS_THISCALL RecordAt_56f120(void*, unsigned char);
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
}
namespace nfs::attrib { void NFS_THISCALL RefreshTuningFields_7ad7d0(void*); }
namespace nfs::stl { unsigned NFS_THISCALL RingPositionOf(const void*, const void*); }
namespace nfs::str { int FormatIgnoringSize(char*, int, const char*, ...); }
namespace nfs::sweep07 { void SelectAndClear(const char*, const void*); }
namespace nfs::sweep51 {
unsigned NFS_STDCALL Index_7a3c70(const unsigned*);
unsigned NFS_STDCALL UIQRCarSelect_GetBonusUnlockText(const unsigned*);
}

namespace nfs::frontend::garage_car_details {
using garage_selection_detail::Database;
using garage_selection_detail::Engine;
using garage_selection_detail::Package;
using garage_selection_detail::Global;
using garage_selection_detail::Field;
// Provider records are not screen layouts. Volatile aliasing views retain the
// individual reads around UI callbacks without inventing a provider owner.
template<class T>
volatile T& At(const void* object, unsigned offset = 0) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
inline const void* Key(unsigned key) {
    return reinterpret_cast<const void*>(key);
}
inline void Raise(GarageScreen* screen, unsigned key) {
    MarkSubtree(SelectByName(Package(screen), Key(key)));
}
inline void Lower(GarageScreen* screen, unsigned key) {
    ClearSubtree(SelectByName(Package(screen), Key(key)));
}
inline void Publish(GarageScreen* screen, unsigned key, unsigned text) {
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(screen)), key, text);
}
inline void Emit(GarageScreen* screen, unsigned key) {
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), const_cast<void*>(Key(key)), Package(screen),
        0);
}
inline void* FindCar(void* table, unsigned handle) {
    return FEPlayerCarDB::LookupRecord(
            reinterpret_cast<FEPlayerCarDB*>(table), handle);
}
} // namespace nfs::frontend::garage_car_details
