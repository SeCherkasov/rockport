#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/init/build_identity.h"
#include "game/frontend/widescreen.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/string/search_operations.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/audio/original_data/objects.h"
#include "game/file/filesystem/data_location.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/garage/main_screen.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <span>

namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}
namespace nfs::shape21 {
bool StateIsOneOfSix();
}
namespace nfs::file {
int Exists(const char* path);
}
namespace nfs::audio {
void NFS_THISCALL Send_4aefe0(void* self, unsigned unused);
}
namespace nfs::frontend {
namespace {

using PackageNameSlot = const char* volatile;

struct BootPackageCatalog {
    PackageNameSlot keyboard;
    PackageNameSlot ntsc[7];
    PackageNameSlot pal[8];
    PackageNameSlot ntscWide[7];
    PackageNameSlot palWide[8];
};

// Retail 58E9C0 walks four ranges within 8F3C54; 569F03 separately uses
// the first cell. The one-past PAL wide cursor does not name the movie data.
BootPackageCatalog bootPackages = {
    reinterpret_cast<const char*>(copy::raw::rdata_008A0148),
    {
        reinterpret_cast<const char*>(copy::raw::rdata_008A0138),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0128),
        reinterpret_cast<const char*>(copy::raw::rdata_008972D8),
        reinterpret_cast<const char*>(copy::raw::rdata_008972AC),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0114),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AFBC),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AE54),
    },
    {
        reinterpret_cast<const char*>(copy::raw::rdata_008A0104),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0138),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0128),
        reinterpret_cast<const char*>(copy::raw::rdata_008972D8),
        reinterpret_cast<const char*>(copy::raw::rdata_008972AC),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0114),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AFBC),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AE54),
    },
    {
        reinterpret_cast<const char*>(copy::raw::rdata_008A0104),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0138),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0128),
        reinterpret_cast<const char*>(copy::raw::rdata_008972D8),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0114),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AFBC),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AE54),
    },
    {
        reinterpret_cast<const char*>(copy::raw::rdata_008A0104),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0138),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0128),
        reinterpret_cast<const char*>(copy::raw::rdata_008972D8),
        reinterpret_cast<const char*>(copy::raw::rdata_008972AC),
        reinterpret_cast<const char*>(copy::raw::rdata_008A0114),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AFBC),
        reinterpret_cast<const char*>(copy::raw::rdata_0089AE54),
    },
};
static_assert(sizeof(BootPackageCatalog) == 31 * sizeof(const char*));

std::span<PackageNameSlot> BootPackageNames(bool pal, bool widescreen) {
    if (pal) {
        if (widescreen) return bootPackages.palWide;
        return bootPackages.pal;
    }
    if (widescreen) return bootPackages.ntscWide;
    return bootPackages.ntsc;
}

__attribute__((naked, noipa))
void NFS_THISCALL RestoreBootPackageDispatch(BootPackage*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_008A0F30, 0x18)) : "memory");
}

template <class T>
__attribute__((always_inline)) inline volatile T& State(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

BootPackage* RecordOf(BootPackageLink* link) {
    return link == nullptr ? nullptr : reinterpret_cast<BootPackage*>(
        reinterpret_cast<unsigned>(link) - offsetof(BootPackage, links));
}

#define BOOT_FRAME \
    volatile unsigned frameAnchor = 0; \
    asm volatile("" : : "m"(frameAnchor) : "memory")
#define BOOT_X87 \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// The ignored comparison still runs. Native reads the current table cell
// and its byte before removing the comparison's two pending words.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReadWidePackage(const char* volatile* actualName) {
    BOOT_FRAME;
    unsigned reply;
    asm volatile("push %[reference]\n\tpush (%%esi)\n\tcall %P[compare]\n\t"
                 "mov (%%esi), %%ecx\n\tmovzbl (%%ecx), %%eax\n\tadd $8, %%esp"
        : "=a"(reply)
        : "S"(actualName), [reference] "i"(&::nfs::copy::raw::rdata_00897284[0]),
          [compare] "i"(&str::CompareNoCase)
        : "ecx", "edx", "cc", "memory", BOOT_X87);
    return reply;
}

void __attribute__((noipa, optimize("no-omit-frame-pointer"))) PopCurrent() {
    BOOT_FRAME;
    asm volatile("mov %[engine], %%ecx\n\tpush $0\n\tcall %P[pop]"
        : : [engine] "m"(State<void*>(NFS_AT(publishedFrontendController))),
            [pop] "i"(&::nfs::frontend::screen_stack_entries::Pop)
        : "eax", "ecx", "edx", "cc", "memory", BOOT_X87);
}

void __attribute__((noipa, optimize("no-omit-frame-pointer")))
PresentJump(const char* heldPackage) {
    BOOT_FRAME;
    asm volatile("mov %[engine], %%ecx\n\tpush $0\n\tpush $0\n\t"
                 "push $0\n\tpush %%esi\n\tcall %P[open]"
        : : "S"(heldPackage), [engine] "m"(State<void*>(NFS_AT(publishedFrontendController))),
            [open] "i"(&::nfs::frontend::screen_stack_entries::Push)
        : "eax", "ecx", "edx", "cc", "memory", BOOT_X87);
}

// Actual carried word is held before pending2. Selection is published while
// those words are pending; only then are the name and fresh engine read.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
PublishBack(BootFlowManager* manager, BootPackage* next,
            const volatile unsigned* actualCarried) {
    BOOT_FRAME;
    asm volatile("mov (%%ebx), %%edx\n\tpush $0\n\tpush %%edx\n\t"
                 "mov %%edi, 12(%%esi)\n\tmov 12(%%edi), %%edx\n\t"
                 "mov %[engine], %%ecx\n\tpush $0\n\tpush %%edx\n\tcall %P[open]"
        : : "S"(manager), "D"(next), "b"(actualCarried),
            [engine] "m"(State<void*>(NFS_AT(publishedFrontendController))),
            [open] "i"(&::nfs::frontend::screen_stack_entries::Switch)
        : "eax", "ecx", "edx", "cc", "memory", BOOT_X87);
}

void __attribute__((noipa, optimize("no-omit-frame-pointer")))
DeletePresentation(void* heldObject, const void* heldTable) {
    BOOT_FRAME;
    // The table is held; its slot is read only after the scalar flag is pending.
    asm volatile("push $1\n\tmov %%esi, %%ecx\n\tcall *(%%edi)"
        : : "S"(heldObject), "D"(heldTable)
        : "eax", "ecx", "edx", "cc", "memory", BOOT_X87);
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer"))) RestartMusic() {
    BOOT_FRAME;
    unsigned reply;
    // Send has a void C++ result, but native Jump keeps its residual upper EAX.
    asm volatile("mov %[music], %%ecx\n\tpush $-1\n\tcall %P[send]"
        : "=a"(reply)
        : [music] "m"(State<void*>(NFS_AT(bss_00911FA8))),
          [send] "i"(&audio::Send_4aefe0)
        : "ecx", "edx", "cc", "memory", BOOT_X87);
    return reply;
}
}  // namespace

struct BootFlowManager::Construction {
    BootFlowManager* manager;
    volatile bool queueCredit;
};

BootFlowManager* NFS_THISCALL BootFlowManager::DeleteStorage(BootFlowManager* manager, unsigned flags) {
    manager->dispatchTable = NFS_AT(rdata_008A17D0);
    reinterpret_cast<containers::IntrusiveObjectList*>(&manager->packages)->Clear();
    if ((flags & 1u) != 0) memory::runtime::Release(manager);
    return manager;
}

void BootFlowManager::ReleaseQueue(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.queueCredit) {
        state.queueCredit = false;
        reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.manager->packages)->Clear();
    }
}

void BootFlowManager::ConstructQueue(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const bool pal = shape21::StateIsOneOfSix();
    const bool retailWide = widescreen::UseRetailWidescreenAssets();
    state.manager->PopulatePackages(pal, retailWide);
    state.manager->SelectInitialPackage();
    state.queueCredit = false;
}

BootFlowManager* NFS_THISCALL BootFlowManager::Construct(BootFlowManager* manager) {
    manager->dispatchTable = NFS_AT(rdata_008A17D0);
    manager->packages.next = &manager->packages;
    manager->packages.previous = &manager->packages;
    Construction state{manager, true};
    platform::RunWithRuntimeCleanup(ConstructQueue, ReleaseQueue, &state);
    return manager;
}

void BootFlowManager::PopulatePackages(bool pal, bool widescreen) {
    for (PackageNameSlot& slot : BootPackageNames(pal, widescreen)) {
        auto* const cursor = &slot;
        if (pal) {
            if (str::CompareNoCase(*cursor, Text(NFS_AT(rdata_0089F7EC))) == 0 &&
                !init::BuildIdentity::ShowLanguageSelection()) {
                continue;
            }
        } else if (widescreen) {
            if (ReadWidePackage(cursor) == 0) continue;
            AppendPackage(cursor);
            continue;
        }
        if (*reinterpret_cast<const volatile char*>(*cursor) != '\0') {
            AppendPackage(cursor);
        }
    }
}

const char* BootFlowManager::KeyboardPackage() {
    return bootPackages.keyboard;
}

void BootFlowManager::AppendPackage(const char* volatile* actualName) {
    // Preserve the existing WidescreenFix queue normalization. This additional
    // comparison remains before allocation. The original table cell is fresh
    // after allocation when the shared splash override did not match.
    const bool sharedSplash = str::CompareNoCase(*actualName, Text(NFS_AT(rdata_008A0114))) == 0;
    auto* const block = static_cast<BootPackage*>(memory::runtime::Allocate(sizeof(BootPackage)));
    BootPackageLink* node = nullptr;
    if (block != nullptr) {
        const char* const freshName = *actualName;
        block->dispatchTable = NFS_AT(rdata_008A0F30, 0x18);
        block->package = sharedSplash ? Text(NFS_AT(rdata_0089F828)) : freshName;
        node = &block->links;
    }
    // Native splices even on allocation failure; do not add a null policy.
    auto* const inserted = ::nfs::Opaque(node);
    auto* const tail = packages.previous;
    tail->next = inserted;
    packages.previous = inserted;
    inserted->previous = tail;
    inserted->next = &packages;
}

void BootFlowManager::SelectInitialPackage() {
    selected = RecordOf(packages.next);
    const char* const first = ::nfs::Opaque(selected)->package;
    if (str::CompareNoCase(Text(NFS_AT(rdata_008A0104)), first) == 0) {
        const bool haveDataDrive = file::GameDataLocation::Available();
        const int markerExists = file::Exists(Text(NFS_AT(rdata_008A17C8)));
        // Native NEG/SBB/INC creates !haveDataDrive, then advances on its zero.
        if (markerExists != 0 || haveDataDrive) {
            selected = RecordOf(::nfs::Opaque(selected)->links.next);
        }
    }
    const char* const chosen = ::nfs::Opaque(selected)->package;
    auto* const manager = FEManager::Current();
    auto* const observed = static_cast<volatile FEManager*>(manager);
    observed->requestedPackage = chosen;
    observed->requestArgument = 0;
    observed->requestPlayers = 0;
}

BootPackage* NFS_THISCALL BootFlowManager::Find(BootFlowManager* manager, const char* package) {
    BootPackage* current = RecordOf(manager->packages.next);
    while (current != reinterpret_cast<BootPackage*>(manager)) {
        if (str::CompareNoCase(::nfs::Opaque(current)->package, package) == 0) return current;
        current = RecordOf(::nfs::Opaque(current)->links.next);
    }
    return nullptr;
}

BootPackage* NFS_THISCALL BootFlowManager::FindContaining(
    BootFlowManager* manager, const char* fragment) {
    BootPackage* current = RecordOf(manager->packages.next);
    while (current != reinterpret_cast<BootPackage*>(manager)) {
        if (str::FindSubstring(::nfs::Opaque(current)->package, fragment) != nullptr) {
            return current;
        }
        current = RecordOf(::nfs::Opaque(current)->links.next);
    }
    return nullptr;
}

BootFlowManager* BootFlowManager::Current() {
    return static_cast<BootFlowManager*>(State<void*>(NFS_AT(bss_0091CF48)));
}

void BootFlowManager::ReleaseBootPresentation() {
    void* const owner = Current();
    if (owner != nullptr) {
        const void* const table = *static_cast<void* volatile*>(owner);
        DeletePresentation(owner, table);
        State<void*>(NFS_AT(bss_0091CF48)) = nullptr;
        GarageMainScreen::QueueReturnEvent();
    }
}

unsigned NFS_THISCALL BootFlowManager::Jump(BootFlowManager* manager, const char* package) {
    BootPackage* const found = Find(manager, package);
    if (found == nullptr) return 0;
    manager->selected = found;
    PopCurrent();
    const char* const chosen = ::nfs::Opaque(manager->selected)->package;
    PresentJump(chosen);
    BootPackage* const last = RecordOf(manager->packages.previous);
    unsigned reply = reinterpret_cast<unsigned>(last);
    if (last == manager->selected) {
        ReleaseBootPresentation();
        reply = RestartMusic();
    }
    return (reply & 0xffffff00u) | 1u;
}

unsigned NFS_THISCALL BootFlowManager::StartAttract(BootFlowManager* manager) {
    BootPackage* const found = FindContaining(manager, Text(NFS_AT(rdata_008A0F4C)));
    return found == nullptr ? 0 : Jump(manager, found->package);
}

unsigned long long BootFlowManager::AdvanceAndPresent(
    BootFlowManager* manager, const volatile unsigned* actualCarried) {
    BootPackage* const next = RecordOf(::nfs::Opaque(manager->selected)->links.next);
    PublishBack(manager, next, actualCarried);
    BootPackage* const last = RecordOf(manager->packages.previous);
    if (last != manager->selected) return reinterpret_cast<unsigned>(last);
    ReleaseBootPresentation();
    return 1ull << 32;
}

unsigned NFS_THISCALL BootFlowManager::StepBack(BootFlowManager*, unsigned) {
    // The cdecl stage borrows the original carried cell. On completion the
    // native entry overwrites that very cell, then tail-dispatches Send with
    // the fresh music owner. A private outgoing copy would lose this alias.
    asm volatile("lea 4(%%esp), %%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[advance]\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\ttest %%edx, %%edx\n\tjnz 1f\n\tret $4\n\t"
        "1: mov %[music], %%ecx\n\tmovl $-1, 4(%%esp)\n\tjmp %P[send]"
        : : [advance] "i"(&BootFlowManager::AdvanceAndPresent),
            [music] "m"(State<void*>(NFS_AT(bss_00911FA8))),
            [send] "i"(&audio::Send_4aefe0)
        : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e9c0, nfs::frontend::BootFlowManager::Construct);
NFS_DIAGNOSTIC_CODE(0x0058e9c0, nfs::frontend::BootFlowManager::Construct);
NFS_BIND_CODE(0x0057da30, nfs::frontend::BootFlowManager::Find);
NFS_DIAGNOSTIC_CODE(0x0057da30, nfs::frontend::BootFlowManager::Find);
NFS_BIND_CODE(0x0057da90, nfs::frontend::BootFlowManager::FindContaining);
NFS_DIAGNOSTIC_CODE(0x0057da90, nfs::frontend::BootFlowManager::FindContaining);
NFS_BIND_CODE(0x0057daf0, nfs::frontend::BootFlowManager::Jump);
NFS_DIAGNOSTIC_CODE(0x0057daf0, nfs::frontend::BootFlowManager::Jump);
NFS_BIND_CODE(0x0057db80, nfs::frontend::BootFlowManager::StartAttract);
NFS_DIAGNOSTIC_CODE(0x0057db80, nfs::frontend::BootFlowManager::StartAttract);
NFS_BIND_CODE(0x0057dbb0, nfs::frontend::BootFlowManager::StepBack);
NFS_DIAGNOSTIC_CODE(0x0057dbb0, nfs::frontend::BootFlowManager::StepBack);

NFS_BIND_CODE(0x0058ec20, nfs::frontend::BootFlowManager::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0058ec20, nfs::frontend::BootFlowManager::DeleteStorage);

NFS_BIND_CODE(0x0057da20, nfs::frontend::RestoreBootPackageDispatch);
NFS_DIAGNOSTIC_CODE(0x0057da20, nfs::frontend::RestoreBootPackageDispatch);
NFS_BIND_CODE(0x0057da00,
    nfs::memory::DeleteOwnedStorage<0x0057da00, &nfs::frontend::RestoreBootPackageDispatch>);
NFS_DIAGNOSTIC_CODE(0x0057da00,
    nfs::memory::DeleteOwnedStorage<0x0057da00, &nfs::frontend::RestoreBootPackageDispatch>);
