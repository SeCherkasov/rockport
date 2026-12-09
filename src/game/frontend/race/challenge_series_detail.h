#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/race/challenge_series_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/race/database/race_bin.h"
#include "game/race/database/race_database.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_588120(void*,void*);
void* NFS_THISCALL Link_5881f0(void*,void*);
void NFS_THISCALL Destroy_510a40(void*);
unsigned char Allowed_576a20(unsigned);
bool NFS_STDCALL Allowed_7a4590(void*);
void MarkSubtree(void*);
void SetField24_515b90(void*,unsigned);
int IndexOfBit_572ff0(unsigned);
void Teardown_57eca0();
void* NFS_THISCALL Dispatch_4ae8f0(void*,int);
namespace challenge_series_detail {
template<class T> volatile T& At(const void* base,unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(base))+offset);
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline volatile ChallengeSeriesScreen* View(ChallengeSeriesScreen* screen) { return screen; }
inline void* Package(ChallengeSeriesScreen* screen) { return const_cast<char*>(View(screen)->base.packageName); }
inline void* Profile() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Hub() { return At<void*>(Profile(),0x10); }
inline race::RaceDatabase* Database() { return static_cast<race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline int Count(void* list,void* until=nullptr) { return CodeAt<int NFS_THISCALL(void*,void*)>(0x0045d3a0u)(list,until); }
inline ChallengeRaceRow* Selected(ChallengeSeriesScreen* screen) { return static_cast<ChallengeRaceRow*>(View(screen)->scroller.selected); }
inline void Queue(ChallengeSeriesScreen* screen,unsigned message) {
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), message,
        static_cast<const char*>(Package(screen)), 0);
}
}
using namespace challenge_series_detail;
} // namespace nfs::frontend
namespace nfs::str { unsigned HashFormatted(const char*,...); }

namespace nfs::sweep52 { void SetPrompt_525d50(const char*,const char*); }
namespace nfs::memory { int Format_4647e0(char*,int,const char*,...); }
