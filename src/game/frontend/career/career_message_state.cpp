#include "game/frontend/career/career_settings.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str { unsigned HashFormatted(const char* format, ...); }
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short HalfWord __attribute__((may_alias));
template<class T> volatile T& Field(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(storage) + offset);
}
}

void CareerSettings::MessageSlot::ResetAvailability(unsigned index) volatile {
    messageIndex = static_cast<unsigned char>(index);
    const unsigned key = str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B0D0)), index);
    if (FindByHash(key, key) == 0) messageIndex = 0xff;
    status = 0;
    // The two remaining bytes belong to the existing serialized record.
}

volatile CareerSettings::MessageSlot& CareerSettings::MessageSlotAt(unsigned index) {
    return *reinterpret_cast<volatile MessageSlot*>(
        reinterpret_cast<unsigned>(this) + 0x12u + index * 4u);
}

void CareerSettings::ClearMessageProgress() {
    Field<Word>(this, 0) = 0;
    Field<Word>(this, 4) = 0;
    Field<unsigned char>(this, 8) = 0x10;
    Field<HalfWord>(this, 0x10) = 0;
    Field<Word>(this, 0xc) = 0;
}

void NFS_THISCALL CareerSettings::ResetMessages(CareerSettings* self) {
    self->ClearMessageProgress();
    for (unsigned index = 0; index != 0x96; ++index) {
        self->MessageSlotAt(index).ResetAvailability(index);
    }
    Field<HalfWord>(self, 0x26a) = 0;
}
}

NFS_BIND_CODE(0x0057f4d0, nfs::frontend::CareerSettings::ResetMessages);
NFS_DIAGNOSTIC_CODE(0x0057f4d0, nfs::frontend::CareerSettings::ResetMessages);
