#include "game/frontend/database/frontend_database.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
typedef attrib::UserProfile* ProfileSlot __attribute__((may_alias));

struct ProfileConstruction {
    attrib::UserProfile* profile;
    volatile bool ownsAllocation = true;
};
}

void NFS_THISCALL cFrontendDatabase::EnsureProfile(cFrontendDatabase* self, int slot) {
    // Preserve the original indexed slot packet without inventing a bound.
    const unsigned slotAddress = reinterpret_cast<unsigned>(self) + 0x10u +
        static_cast<unsigned>(slot) * 4u;
    auto& cell = *reinterpret_cast<volatile ProfileSlot*>(slotAddress);
    if (cell != nullptr) return;
    using Profile = attrib::UserProfile;
    ProfileConstruction construction{
        static_cast<Profile*>(memory::runtime::Allocate(sizeof(Profile)))
    };
    if (construction.profile != nullptr) {
        // Native 8D5EEC and its unwind action at 873D90 own the allocation
        // until the constructor returns, before publication or defaulting.
        platform::RunWithRuntimeCleanup(
            [](void* payload) {
                auto& state = *static_cast<ProfileConstruction*>(payload);
                state.profile = Profile::Construct(state.profile);
                state.ownsAllocation = false;
            },
            [](void* payload) {
                auto& state = *static_cast<ProfileConstruction*>(payload);
                if (state.ownsAllocation) {
                    state.ownsAllocation = false;
                    memory::runtime::Release(state.profile);
                }
            },
            &construction);
    }
    cell = construction.profile;
    // As in 5ABAAE, even a null allocation is published before defaulting.
    Profile::Default(construction.profile, slot, 1);
}

void NFS_THISCALL cFrontendDatabase::DestroyProfiles(cFrontendDatabase* self) {
    const unsigned firstSlot = reinterpret_cast<unsigned>(self) + 0x10u;
    for (unsigned index = 0; index != 2; ++index) {
        // Read the second slot only after releasing the first profile.
        auto* const profile = *reinterpret_cast<volatile ProfileSlot*>(firstSlot + index * 4u);
        if (profile != nullptr) {
            attrib::UserProfile::Release(profile);
        }
    }
    // Native leaves both pointer cells unchanged, including their freed values.
}
}
NFS_BIND_CODE(0x005aba50, nfs::frontend::cFrontendDatabase::EnsureProfile);
NFS_DIAGNOSTIC_CODE(0x005aba50, nfs::frontend::cFrontendDatabase::EnsureProfile);
NFS_BIND_CODE(0x0058fe70, nfs::frontend::cFrontendDatabase::DestroyProfiles);
NFS_DIAGNOSTIC_CODE(0x0058fe70, nfs::frontend::cFrontendDatabase::DestroyProfiles);
