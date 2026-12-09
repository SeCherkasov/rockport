#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/input/frontend_cursor.h"
#pragma once
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/screens/track_selection_screen.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/parameters/custom_race.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
}
namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
void NFS_THISCALL Destroy_510a40(void*);
bool NFS_THISCALL NameExists_516b50(void*, const char*);
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
bool HasString_56bc00(unsigned);
unsigned NFS_STDCALL HashFor_56e010(unsigned);
unsigned NFS_STDCALL TokenFor_56e090(unsigned);
void ClearSubtree(void*);
void MarkSubtree(void*);
void SetField24_515b90(void*, unsigned);
void SetTagged_515bb0(void*, unsigned);
void* NFS_THISCALL FormatElapsedTime_6547a0(void*, void*, unsigned);
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
bool PointInBounds_54e760(float, float, void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
}

namespace nfs::stl { unsigned NFS_THISCALL RingPositionOf(const void*, const void*); }

namespace nfs::frontend::track_selection_detail {
template<class T> volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline volatile TrackSelectionScreen* View(TrackSelectionScreen* self) { return self; }
inline const char* Screen(TrackSelectionScreen* self) { return View(self)->base.packageName; }
inline void* Config() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Screens() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline ::nfs::race::RaceDatabase* World() {
    return static_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
}
inline int KindOf(TrackSelectionScreen* self) {
    return static_cast<int>(View(self)->selectedRace->RaceType());
}
inline void MarkNamed(TrackSelectionScreen* self, unsigned key) {
    MarkSubtree(SelectByName(Screen(self), reinterpret_cast<const void*>(key)));
}
inline void ClearNamed(TrackSelectionScreen* self, unsigned key) {
    ClearSubtree(SelectByName(Screen(self), reinterpret_cast<const void*>(key)));
}
inline bool Metric() { return At<unsigned char>(At<void*>(Config(), 0x10), 0x3b) == 1; }
inline long double Wide(float value) { return value; }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
inline void PublishMap(TrackSelectionScreen* self) {
    void* const widget = View(self)->mapWidget;
    auto* const race = View(self)->selectedRace;
    ::nfs::frontend::UITrackMapStreamer::Attach(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(&self->map),
        race,
        widget,
        nullptr,
        nullptr);
}
using PostEventFn = void(const char*, unsigned, unsigned);
using SetFieldFn = int(const char*, unsigned, const char*, ...);
constexpr unsigned kDecimal = ::nfs::copy::at::rdata_0089D748 + 0x1c;
constexpr unsigned kString = ::nfs::copy::at::singleStringFormat;
constexpr unsigned kZero = ::nfs::copy::at::zeroDigitToken;
constexpr unsigned kEmpty = ::nfs::copy::at::sharedZeroSentinel;
constexpr unsigned kDash = ::nfs::copy::at::rdata_0089C320 + 8;
constexpr unsigned kOneDigit = ::nfs::copy::at::rdata_0089DCBC;
constexpr unsigned kNoDigit = ::nfs::copy::at::rdata_0089D890;
constexpr unsigned kRivalAka = ::nfs::copy::at::rdata_008B75C4;
constexpr unsigned kTrackName = ::nfs::copy::at::rdata_0089D7C4;
} // namespace nfs::frontend::track_selection_detail
