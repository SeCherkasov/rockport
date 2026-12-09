#include "game/attrib/profiles/user_profile.h"
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"

#include <new>
#include <type_traits>

namespace nfs::frontend {
void* NFS_THISCALL ConstructOptions_5796a0(void*);
void* NFS_THISCALL Construct_5902e0(void*);
}

namespace nfs::attrib {
namespace {

UserProfile* __attribute__((noipa, force_align_arg_pointer)) InitializeProfile(UserProfile* self) {
    static_assert(std::is_trivially_default_constructible_v<UserProfile>);
    self = ::new (self) UserProfile;
    frontend::ConstructOptions_5796a0(&self->displaySettings);
    // 565FB0 initializes these fields in order, and the iterator ignores its return.
    for (volatile auto& record : self->careerRecords) {
        record.kind = 0xff;
        record.unk01 = 0;
        record.unk02 = 0;
    }
    frontend::Construct_5902e0(&self->carDatabase);

    // The constructor clears only these runs, not the complete saved history.
    // Keep the bulk and individual stores as witnessed in both construction paths.
    auto* const records = self->pursuitHistory;
    ZeroWordsBlock(records + 0xa2c / 4, 0x46);
    for (unsigned byte = 0xb44; byte != 0xb64; byte += 4)
        static_cast<volatile unsigned*>(records)[byte / 4] = 0;
    ZeroWordsBlock(records + 0xb64 / 4, 0x14);
    for (unsigned byte = 0xbb4; byte != 0xbd4; byte += 4)
        static_cast<volatile unsigned*>(records)[byte / 4] = 0;
    return self;
}

}  // namespace

UserProfile* NFS_THISCALL UserProfile::Construct(UserProfile* self) {
    return InitializeProfile(self);
}

void UserProfile::SetDefaultCar(unsigned key) {
    static_cast<volatile unsigned&>(career.field_0) = key;
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL UserProfile::IsProfileNamed(const UserProfile*) {
    asm volatile("movb %c0(%%ecx),%%al\n\tret"
                 :: "i"(offsetof(UserProfile, loaded)) : "eax", "memory");
}

void UserProfile::Release(UserProfile* self) {
    // The only native destructor callback (565FC0) is a bare return.
    self->~UserProfile();
    memory::runtime::Release(self);
}
}

NFS_BIND_CODE(0x00599290, nfs::attrib::UserProfile::Construct);
NFS_DIAGNOSTIC_CODE(0x00599290, nfs::attrib::UserProfile::Construct);
NFS_BIND_CODE(0x0056db10, nfs::attrib::UserProfile::IsProfileNamed);
NFS_DIAGNOSTIC_CODE(0x0056db10, nfs::attrib::UserProfile::IsProfileNamed);
