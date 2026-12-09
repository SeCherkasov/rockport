#include "game/frontend/database/frontend_database.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/memory/allocation/heap.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* AcquireSharedRecord_634370();

namespace {
template<class T> volatile T& Cell(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

// Each query is a new module lookup. Callbacks may change the save size.
unsigned ProfileImageBytes() {
    const unsigned module = reinterpret_cast<unsigned>(AcquireSharedRecord_634370());
    const void* const device = Cell<void*>(module + 8u);
    const unsigned size = input::ActionBindingTable::ProfileBindingBytes(device);
    return size * 0x13u + 0xf4b8u;
}

bool SameImageBytes(unsigned first, unsigned second, unsigned count) {
    const void* left = reinterpret_cast<const void*>(first);
    const void* right = reinterpret_cast<const void*>(second);
    bool differ;
    asm volatile("xor %%eax,%%eax\n\trepz cmpsb"
        : "=@ccnz"(differ), "+S"(left), "+D"(right), "+c"(count)
        : : "eax", "memory");
    return !differ;
}
}

void NFS_THISCALL cFrontendDatabase::CreateProfileBackup(
        cFrontendDatabase* self, unsigned char wanted) {
    volatile cFrontendDatabase* const state = self;
    if (state->profileBackup != nullptr || wanted == 0) return;
    const unsigned allocationSize = ProfileImageBytes();
    void* const image = memory::HeapAlloc(allocationSize, 0x40u);
    state->profileBackup = image;
    const unsigned savedSize = ProfileImageBytes();
    auto* const profile = static_cast<attrib::UserProfile*>(state->userProfile);
    void* const currentImage = state->profileBackup;
    // A null allocation is still published and passed to Save, as in native.
    profile->WriteImage(currentImage, savedSize);
}

void cFrontendDatabase::ReleaseProfileBackup() {
    volatile cFrontendDatabase* const state = this;
    void* const image = state->profileBackup;
    if (image != nullptr) {
        memory::HeapFree(image);
        state->profileBackup = nullptr;
    }
}

void NFS_THISCALL cFrontendDatabase::RestoreProfileBackup(cFrontendDatabase* self) {
    volatile cFrontendDatabase* const state = self;
    if (state->profileBackup == nullptr) return;
    const unsigned size = ProfileImageBytes();
    auto* const profile = static_cast<attrib::UserProfile*>(state->userProfile);
    auto* const image = static_cast<unsigned char*>(state->profileBackup);
    profile->ReadImage(image, size, 1, 0);
    // Load may replace the backup pointer. Release its freshly published value.
    self->ReleaseProfileBackup();
}

unsigned char cFrontendDatabase::CompareProfileBackup(unsigned currentImage) {
    volatile cFrontendDatabase* const state = this;
    unsigned char changed = 1;
    if (Cell<unsigned char>(NFS_AT(bss_0091CF95)) != 0) {
        unsigned offset = 0;
        for (;;) {
            const unsigned bound = ProfileImageBytes();
            if (static_cast<int>(offset) >= static_cast<int>(bound)) break;
            unsigned run = ProfileImageBytes() - offset;
            if (static_cast<int>(run) > 8) run = 8;
            const unsigned backup = reinterpret_cast<unsigned>(state->profileBackup);
            if (!SameImageBytes(currentImage + offset, backup + offset, run)) {
                changed = 1;
                break;
            }
            changed = 0;
            offset += 8u;
        }
    } else {
        const unsigned count = ProfileImageBytes();
        const unsigned backup = reinterpret_cast<unsigned>(state->profileBackup);
        if (SameImageBytes(currentImage, backup, count)) changed = 0;
    }
    return changed;
}

unsigned char NFS_THISCALL cFrontendDatabase::ConsumeProfileBackupChanges(
        cFrontendDatabase* self) {
    volatile cFrontendDatabase* const state = self;
    if (state->profileBackup == nullptr) return 0;
    const unsigned allocationSize = ProfileImageBytes();
    void* const currentImage = memory::HeapAlloc(allocationSize, 0x40u);
    const unsigned savedSize = ProfileImageBytes();
    auto* const profile = static_cast<attrib::UserProfile*>(state->userProfile);
    profile->WriteImage(currentImage, savedSize);
    const unsigned char changed = self->CompareProfileBackup(
        reinterpret_cast<unsigned>(currentImage));
    memory::HeapFree(currentImage);
    self->ReleaseProfileBackup();
    return changed;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00599500, nfs::frontend::cFrontendDatabase::CreateProfileBackup);
NFS_DIAGNOSTIC_CODE(0x00599500, nfs::frontend::cFrontendDatabase::CreateProfileBackup);
NFS_BIND_CODE(0x00599570, nfs::frontend::cFrontendDatabase::ConsumeProfileBackupChanges);
NFS_DIAGNOSTIC_CODE(0x00599570, nfs::frontend::cFrontendDatabase::ConsumeProfileBackupChanges);
NFS_BIND_CODE(0x005ace40, nfs::frontend::cFrontendDatabase::RestoreProfileBackup);
NFS_DIAGNOSTIC_CODE(0x005ace40, nfs::frontend::cFrontendDatabase::RestoreProfileBackup);
