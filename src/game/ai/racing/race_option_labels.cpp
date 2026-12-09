#include "game/ai/legacy/aiskill.h"
#include "game/ai/racing/catchup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);
}

namespace nfs::ai {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0056DBE0 returns record B of the existing frontend database.
using OptionRecordFn = unsigned char* NFS_THISCALL(void* self, int index);
using SetOptionHashFn = void(void* object, unsigned hash);
} // namespace

unsigned AISkill::SkillLabel(unsigned char value) {
    switch (value) {
    case 0: return 0x61973E01u;
    case 1: return 0x3747F6D0u;
    case 2: return 0x6198E2EEu;
    default: return 0;
    }
}

// 0x007AC150: publish the title before rereading the selected-value object.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL AISkill::Draw(AISkill* self) {
    const unsigned char* record = ::nfs::CodeAt<OptionRecordFn>(0x0056dbe0u)(
        NFS_OBJ(bss_0091CF90, .field_00), 0xB);
    const unsigned hash = SkillLabel(record[0x8]);
    ::nfs::Named<SetOptionHashFn>(&::nfs::frontend::PublishField_515c00)(
        self->field_2c, 0x4D156786u);
    ::nfs::Named<SetOptionHashFn>(&::nfs::frontend::PublishField_515c00)(
        self->field_30, hash);
}

// 0x007AC230: this setting publishes its selected value before the title.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CatchUp::Draw(CatchUp* self) {
    const unsigned char* const record =
        ::nfs::CodeAt<OptionRecordFn>(0x0056dbe0u)(
            NFS_OBJ(bss_0091CF90, .field_00), 0xb);
    const unsigned hash = record[0xb] != 0 ? 0x417b2604u : 0x70dfe5c2u;
    ::nfs::Named<SetOptionHashFn>(&::nfs::frontend::PublishField_515c00)(
        self->field_30, hash);
    ::nfs::Named<SetOptionHashFn>(&::nfs::frontend::PublishField_515c00)(
        self->field_2c, 0x8b8e913au);
}
} // namespace nfs::ai

NFS_BIND_CODE(0x007ac150, nfs::ai::AISkill::Draw);
NFS_DIAGNOSTIC_CODE(0x007ac150, nfs::ai::AISkill::Draw);
NFS_BIND_CODE(0x007ac230, nfs::ai::CatchUp::Draw);
NFS_DIAGNOSTIC_CODE(0x007ac230, nfs::ai::CatchUp::Draw);
