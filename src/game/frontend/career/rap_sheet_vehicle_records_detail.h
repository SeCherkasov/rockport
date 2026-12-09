#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/frontend/career/rap_sheet_vehicle_records.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"
#include <bit>

namespace nfs::frontend {
void* NFS_THISCALL Construct_588100(void*, unsigned);
void NFS_THISCALL Construct_5881c0(void*, void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void* NFS_THISCALL RecordAt_56ecf0(void*, int);
void* NFS_THISCALL RecordAt_56f120(void*, unsigned char);
unsigned NFS_THISCALL BothHalves_56f180(void*, unsigned);
unsigned NFS_THISCALL NameHash_591160(void*);
unsigned NFS_THISCALL WeighInfractions_581cb0(void*);
unsigned FindOrFallback(unsigned);
}
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend::vehicle_records_detail {
template<class T> inline volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> inline volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Field(void* object, unsigned offset) { return static_cast<unsigned char*>(object) + offset; }
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline unsigned ColumnFormat(unsigned column) {
    switch (column) {
    case 0: return NFS_AT(rdata_0089D4AC);
    case 1: return NFS_AT(rdata_0089D4A0);
    case 2: return NFS_AT(rdata_0089D494);
    case 3: return NFS_AT(rdata_0089D488);
    case 4: return NFS_AT(rdata_0089D47C);
    case 5: return NFS_AT(rdata_0089D470);
    default: return NFS_AT(rdata_0089D464);
    }
}
}  // namespace nfs::frontend::vehicle_records_detail
