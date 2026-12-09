#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/frontend/online/room_car_selection.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* head, const void* node);
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
void NFS_THISCALL SortPass_462830(void* head, int (*compare)(void*, void*));
}
namespace nfs::str {
char* Copy(char* destination, const char* source);
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void* records, int index);
void* NFS_THISCALL RecordAt_56ecf0(void* records, int index);
unsigned NFS_THISCALL BothHalves_56f180(void* record, unsigned mask);
void* NFS_THISCALL FindRecord_56ecc0(void* database, unsigned payload);
void* NFS_THISCALL RecordAt_56f100(void* database, unsigned char index);
unsigned NFS_THISCALL NameHash_591160(void* record);
bool HasString_56bc00(unsigned key);
unsigned FindOrFallback(unsigned key);
int NFS_THISCALL Attribute_581bf0(void* record);
void* NFS_THISCALL Counterpart_592410(void* list, const void* row);
void* NFS_THISCALL LookupName(void* engine, const char* name);
void* NFS_THISCALL FindByMatcher(void* owner, const void* key);
namespace room_car_detail {
template <class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Back4(void* link) {
    return link == nullptr ? nullptr : static_cast<unsigned char*>(link) - 4;
}
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* SettingsRecord() { return RecordAt_56dbe0(Settings(), 0xb); }
inline void QueueReturn(void* package) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), 0xd9656becu,
        static_cast<const char*>(static_cast<const void*>(package)), -1, 0xff);
}
}
} // namespace nfs::frontend
