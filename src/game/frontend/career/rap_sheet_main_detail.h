#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/career/rap_sheet_main.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void MarkSubtree(void*);
void ClearSubtree(void*);
unsigned Choose_511570();
unsigned char ButtonByte_571e80(const char*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
unsigned FindOrFallback(unsigned);

namespace rap_sheet_detail {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* World() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Profile() { return At<void*>(World(), 0x10); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline volatile unsigned& RivalIndex() { return Global<unsigned>(NFS_AT(bss_0091CA3C)); }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
inline const char* Localized(unsigned key) { return Text(FindOrFallback(key)); }
inline const void* Key(unsigned key) { return reinterpret_cast<const void*>(key); }
inline volatile RapSheetMainScreen& Fields(RapSheetMainScreen* screen) { return *screen; }
inline const char* Package(RapSheetMainScreen* screen) {
    return Fields(screen).menu.base.packageName;
}
inline void Publish(const char* package, unsigned key, const char* format, unsigned value) {
    FormatPackageText(const_cast<char*>(package), key, format, value);
}
inline void Publish(const char* package, unsigned key, const char* format, const char* value) {
    FormatPackageText(const_cast<char*>(package), key, format, value);
}
void SelectAndClear(const char* package, unsigned collection, unsigned child);
}
}  // namespace nfs::frontend

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::init { void* NFS_THISCALL Construct_621e80(void*, unsigned); }
namespace nfs::str {
unsigned HashFormatted(const char*, ...);
int FormatIgnoringSize(char*, int, const char*, ...);
}
