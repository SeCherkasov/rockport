#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memcard_list_screen.h"
#include "core/original.h"
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/widgets/feobject.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*,const char*);
void* NFS_THISCALL FindByMatcher(void*,const void*);
void NFS_THISCALL MarkPeer_592710(void*,void*);
void* NFS_THISCALL PushEntry_5868e0(void*,void*);
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void*);
void NFS_THISCALL StepListPointer_5a5540(void*);
void* NFS_THISCALL AddText_51dcf0(void*,const char*,unsigned);
int NFS_THISCALL Check_469120(const void*);
int IndexOfBit_572ff0(unsigned);

namespace memcard_list_detail {
template<class T> volatile T& At(const void* base,unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(base))+offset);
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline void* CurrentSlots() { return Global<void*>(NFS_AT(bss_0091CB20)); }
inline void* CurrentRecord() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Registry() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline volatile MemcardListScreen* View(MemcardListScreen* screen) { return screen; }
inline const char* Package(MemcardListScreen* screen) { return View(screen)->base.packageName; }
// The inlined lookup holds the wrapper, but reads its engine again on fallback.
void* FindNamedPackage(const char* name,volatile unsigned* observedLength = nullptr);
}
using namespace memcard_list_detail;
} // namespace nfs::frontend
namespace nfs::sweep22 {
void NFS_THISCALL MarkSubtrees_586830(void*);
void NFS_THISCALL Relayout_5926b0(void*,unsigned char);
}
namespace nfs::sweep52 { void NFS_THISCALL Notify_527370(void*,void*,void*); }
namespace nfs::input { unsigned GetData_660100(unsigned,unsigned); }
