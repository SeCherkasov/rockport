#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/career/career_main_screen.h"
#include "game/frontend/manager/manager.h"
#include "game/memory/runtime_memory.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "game/text/game_language.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend {
unsigned char ButtonByte_571e80(const char*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void* NFS_STDCALL MeasureCompletion_5a8780(void*);
void NFS_THISCALL ShowRide_5a3b60(void*);
void Dispatch_56c5b0();
namespace career_main_detail {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
inline const char* Text(unsigned value) { return reinterpret_cast<const char*>(value); }
inline void* World() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Profile() { return At<void*>(World(), 0x10); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline race::RaceDatabase* Database() {
    return static_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
}
inline const char* Package(CareerMainScreen* screen) {
    return static_cast<volatile CareerMainScreen*>(screen)->menu.base.packageName;
}
inline void Publish(const char* package, unsigned key, const char* format, unsigned value) {
    FormatPackageText(const_cast<char*>(package), key, format, value);
}
}
}  // namespace nfs::frontend
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
