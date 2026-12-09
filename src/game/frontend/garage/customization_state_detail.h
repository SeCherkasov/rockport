#pragma once

#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/fill.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Reset_581c20(void*);
void NFS_THISCALL Fill_56f2b0(void*, void*);
void NFS_THISCALL Store_56f270(void*, unsigned, void*);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
bool NFS_THISCALL Test_56f210(void*, void*);
bool NFS_THISCALL NameExists_516b50(void*, const char*);
void* FieldOfNamed_591e90(const char*);
}
namespace nfs::frontend::customization_state {

template<class T> volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline volatile CarCustomizeManager* View(CarCustomizeManager* self) { return self; }
inline attrib::CollectionHandle* Vehicle(CarCustomizeManager* self) {
    return reinterpret_cast<attrib::CollectionHandle*>(reinterpret_cast<unsigned>(self) + 8u);
}
inline void* Record(CarCustomizeManager* self) { return self->field_1c; }
inline void* CurrentDatabase() {
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(At<void*>(settings, 0x10)) + 0x414u);
}
inline unsigned CurrentCarKey(CarCustomizeManager* self) {
    return At<unsigned>(View(self)->field_4, 0);
}
inline unsigned char CurrentCustomizationIndex(CarCustomizeManager* self) {
    return At<unsigned char>(View(self)->field_4, 0x10);
}

// Ring pointers address next at +4 inside the carrier. Only this prefix is read.
struct __attribute__((may_alias)) ChangeNode {
    unsigned unk00;
    void* volatile next;
    void* volatile previous;
    void* volatile change;
};
struct __attribute__((may_alias)) Change {
    unsigned char unk00[0xc];
    void* volatile part;
    volatile unsigned partIndex;
    volatile unsigned setting;
    volatile unsigned settingIndex;
    volatile unsigned char isSetting;
};
static_assert(offsetof(ChangeNode, next) == 4);
static_assert(offsetof(ChangeNode, change) == 0xc);
static_assert(offsetof(Change, isSetting) == 0x1c);
static_assert(sizeof(RideInfo) == 0x310);
static_assert(offsetof(CarCustomizeManager, field_1c) - 8 == sizeof(attrib::CollectionHandle));
void PublishRide(RideInfo& ride);

} // namespace nfs::frontend::customization_state
