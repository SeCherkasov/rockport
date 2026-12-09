#include "game/camera/controllers/camera_registry_storage.h"
#include "game/camera/controllers/cameraai_director.h"
#include "core/original_data/location.h"
#include "game/runtime/original_data/objects.h"
#include "game/camera/controllers/camera_director_action_registry.h"

#include "core/hash.h"
#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::hash { unsigned long long Hash64String(const char*); }
namespace nfs::sweep24 {
void StoreQuadruple_4d5ce0(unsigned, unsigned, unsigned, unsigned, int);
}

namespace nfs::camera {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template<auto NodeAddress, auto NameAddress, unsigned FactoryAddress>
void RegisterDirectorAction() {
    auto* const node = reinterpret_cast<DirectorActionRegistration*>(NodeAddress.Address());
    auto& entry = *static_cast<volatile DirectorActionRegistration*>(node);
    auto& head = Global<DirectorActionRegistration*>(NFS_AT(bss_009111FC));

    // A startup slot publishes the key before reading the old head.
    entry.key = HashString_5cc240(reinterpret_cast<const char*>(NameAddress.Address()));
    DirectorActionRegistration* const previous = head;
    entry.create = CodeAddress<DirectorActionFactory*>(FactoryAddress);
    entry.next = previous;
    head = node;
}

unsigned RegistryBase() {
    return Global<unsigned>(::nfs::camera::CameraDirectorRegistryDataAddress());
}
unsigned RegistryCount() {
    return Global<unsigned>(::nfs::camera::CameraDirectorRegistryCountAddress());
}
CameraAI_Director* EntryAt(unsigned address) {
    return *reinterpret_cast<CameraAI_Director* volatile*>(address);
}
unsigned RegistryEnd(unsigned base, unsigned count) {
    // Native LEA uses raw DWORD arithmetic, including count*4 wrap.
    return base + count * 4u;
}

// The raw low word is captured before the slot becomes pending. Remaining
// name words are read after the sixteen-byte outgoing record is reserved.
__attribute__((naked, noipa))
void PublishSelectedAction(CameraAI_Director*, CameraDirectorAction*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-12\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-16\n\t"
        "movl 8(%%ebp),%%esi\n\tmovl 12(%%ebp),%%edi\n\t"
        "movl 8(%%esi),%%ecx\n\tmovl %%edi,0x20(%%esi)\n\t"
        "movl 0x10(%%esi),%%edx\n\tpushl %%ecx\n\tsubl $16,%%esp\n\t"
        "movl %%esp,%%eax\n\tmovl %%edx,(%%eax)\n\t"
        "movl 0x14(%%esi),%%ecx\n\tmovl %%ecx,4(%%eax)\n\t"
        "movl 0x18(%%esi),%%edx\n\tmovl %%edx,8(%%eax)\n\t"
        "movl 0x1c(%%esi),%%ecx\n\tmovl %%ecx,12(%%eax)\n\t"
        "call %c[publish]\n\taddl $20,%%esp\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [publish] "i"(&sweep24::StoreQuadruple_4d5ce0) : "memory");
}

// Hashing writes directly into the pending by-value SelectShot record.
// The second hash argument is pushed before publishing the first hash pair;
// reset's four clears occur with the first hash word already pending.
template<bool reset>
__attribute__((naked, noipa))
void BuildShotAndSelect(CameraAI_Director*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t.cfi_offset 3,-12\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-20\n\t"
        "movl 8(%%ebp),%%esi\n\tmovl 12(%%ebp),%%ebx\n\t"
        "subl $16,%%esp\n\tmovl %%esp,%%edi\n\tpushl %%ebx\n\t"
        ".if %c[reset]\n\t"
        "movl $0,0x2b8(%%esi)\n\tmovl $0,0x2b4(%%esi)\n\t"
        "movb $0,0x2bc(%%esi)\n\tmovl $0,0x2c0(%%esi)\n\t.endif\n\t"
        "call %c[hash64]\n\tpushl %%ebx\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%edx,4(%%edi)\n\t"
        "call %c[hash32]\n\taddl $8,%%esp\n\t"
        "movl %%esi,%%ecx\n\tmovl %%eax,8(%%edi)\n\t"
        "movl %%ebx,12(%%edi)\n\tcall %c[select]\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [reset] "i"(reset ? 1 : 0), [hash64] "i"(&hash::Hash64String),
            [hash32] "i"(&HashString), [select] "i"(&SelectCameraDirectorShot)
        : "memory");
}
} // namespace

void CameraAI_Director::SelectShot(volatile DirectorShotName& actualName) {
    const char* const text = actualName.text;
    const unsigned high = actualName.high;
    const unsigned low = actualName.low;
    shotText = text;
    const unsigned folded = actualName.folded;
    shotLow = low;
    shotHigh = high;
    shotHash = folded;

    CameraDirectorAction* const current = action;
    if (current != nullptr) {
        current->callbacks->copyName(current, &actualName);
        const char* const rewritten = actualName.text;
        if (rewritten != nullptr && *rewritten != '\0') {
            const unsigned rewrittenHigh = actualName.high;
            const unsigned rewrittenFolded = actualName.folded;
            shotText = rewritten;
            shotLow = actualName.low;
            shotHigh = rewrittenHigh;
            shotHash = rewrittenFolded;
        }
    }
    CameraDirectorAction* const installed = action;
    if (installed != nullptr) {
        const volatile DirectorShotName* const running =
            installed->callbacks->name(installed);
        const unsigned runningLow = running->low;
        if (runningLow == shotLow) {
            const unsigned runningHigh = running->high;
            if (runningHigh == shotHigh) return;
        }
    }
    const char* const wanted = shotText;
    if (wanted == nullptr || *wanted == '\0') return;
    DirectorActionRegistration* node = Global<DirectorActionRegistration*>(
        NFS_AT(bss_009111FC));
    const unsigned key = shotHash;
    if (node == nullptr) return;
    while (node->key != key) {
        node = node->next;
        if (node == nullptr) return;
    }
    CameraDirectorAction* made = node->create(this);
    asm volatile("" : "+D"(made) : : "memory");
    if (made == nullptr) return;
    CameraDirectorAction* const previous = action;
    if (previous != nullptr) {
        previous->callbacks->dispose(previous, 1);
        action = nullptr;
    }
    PublishSelectedAction(this, made);
}

void CameraAI_Director::Reset() {
    const char* const defaultShot =
        reinterpret_cast<const char*>(
            NFS_AT(rdata_00894C1C, offsetof(copy::Rdata_00894C1C, field_04)));
    BuildShotAndSelect<true>(this, defaultShot);
    CameraDirectorAction* const installed = action;
    if (installed != nullptr) installed->callbacks->reset(installed);
}

void CameraAI_Director::SendMatching(
    const volatile int& actualSlot, const char* const volatile& actualText) {
    unsigned base = RegistryBase();
    const unsigned initialCount = RegistryCount();
    unsigned cursor = base;
    if (cursor == RegistryEnd(base, initialCount)) return;
    const char* heldText = actualText;
    asm volatile("" : "+D"(heldText) : : "memory");
    do {
        CameraAI_Director* const director = EntryAt(cursor);
        // First original formal is reread on every iteration; text is held.
        const int wantedSlot = actualSlot;
        if (director->slot == wantedSlot) {
            BuildShotAndSelect<false>(director, heldText);
            base = RegistryBase();
        }
        const unsigned count = RegistryCount();
        cursor += 4u;
        // The nonmatching branch retains its previous base, as native EAX does.
        if (cursor == RegistryEnd(base, count)) return;
    } while (true);
}

void CameraAI_Director::ResetAll() {
    const unsigned initialCount = RegistryCount();
    const unsigned initialBase = RegistryBase();
    unsigned cursor = initialBase;
    if (cursor == RegistryEnd(initialBase, initialCount)) return;
    do {
        EntryAt(cursor)->Reset();
        const unsigned base = RegistryBase();
        const unsigned count = RegistryCount();
        cursor += 4u;
        if (cursor == RegistryEnd(base, count)) return;
    } while (true);
}

__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL SelectCameraDirectorShot(CameraAI_Director* owner,
                                           DirectorShotName name) {
    owner->SelectShot(name);
}
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void SendCameraDirectorShot(int slot, const char* text) {
    CameraAI_Director::SendMatching(slot, text);
}
void NFS_THISCALL ResetCameraDirector(CameraAI_Director* owner) { owner->Reset(); }
void ResetCameraDirectors() { CameraAI_Director::ResetAll(); }
} // namespace nfs::camera

NFS_BIND_CODE(0x004797F0, nfs::camera::SelectCameraDirectorShot);
NFS_DIAGNOSTIC_CODE(0x004797F0, nfs::camera::SelectCameraDirectorShot);
NFS_BIND_CODE(0x00479EB0, nfs::camera::SendCameraDirectorShot);
NFS_DIAGNOSTIC_CODE(0x00479EB0, nfs::camera::SendCameraDirectorShot);
NFS_BIND_CODE(0x0047CBE0, nfs::camera::ResetCameraDirector);
NFS_DIAGNOSTIC_CODE(0x0047CBE0, nfs::camera::ResetCameraDirector);
NFS_BIND_CODE(0x0047CC50, nfs::camera::ResetCameraDirectors);
NFS_DIAGNOSTIC_CODE(0x0047CC50, nfs::camera::ResetCameraDirectors);

// CDActionDrive
NFS_BIND_CODE(0x00884d00, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911110), NFS_COPY_LOCATION(rdata_00894C1C, 0x4), 0x00485ba0u>);
NFS_DIAGNOSTIC_CODE(0x00884d00, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911110), NFS_COPY_LOCATION(rdata_00894C1C, 0x4), 0x00485ba0u>);
// CDActionTrackCar
NFS_BIND_CODE(0x00884d40, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_0091113C), NFS_COPY_LOCATION(rdata_00894FE8), 0x00485c70u>);
NFS_DIAGNOSTIC_CODE(0x00884d40, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_0091113C), NFS_COPY_LOCATION(rdata_00894FE8), 0x00485c70u>);
// CDActionTrackCop
NFS_BIND_CODE(0x00884d80, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911148), NFS_COPY_LOCATION(rdata_00894FFC), 0x00485d40u>);
NFS_DIAGNOSTIC_CODE(0x00884d80, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911148), NFS_COPY_LOCATION(rdata_00894FFC), 0x00485d40u>);
// CDActionShowcase
NFS_BIND_CODE(0x00884dc0, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911164), NFS_COPY_LOCATION(rdata_00894C70), 0x00485e10u>);
NFS_DIAGNOSTIC_CODE(0x00884dc0, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911164), NFS_COPY_LOCATION(rdata_00894C70), 0x00485e10u>);
// CDActionDebug
NFS_BIND_CODE(0x00884e00, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911170), NFS_COPY_LOCATION(rdata_00895228), 0x004841d0u>);
NFS_DIAGNOSTIC_CODE(0x00884e00, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911170), NFS_COPY_LOCATION(rdata_00895228), 0x004841d0u>);
// CDActionIce
NFS_BIND_CODE(0x00884e40, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911154), NFS_COPY_LOCATION(rdata_00894CBC), 0x00485ee0u>);
NFS_DIAGNOSTIC_CODE(0x00884e40, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_00911154), NFS_COPY_LOCATION(rdata_00894CBC), 0x00485ee0u>);
// CDActionDebugWatchCar
NFS_BIND_CODE(0x00884ea0, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_0091111C), NFS_COPY_LOCATION(rdata_00895264), 0x00485990u>);
NFS_DIAGNOSTIC_CODE(0x00884ea0, nfs::camera::RegisterDirectorAction<
    NFS_COPY_LOCATION(bss_0091111C), NFS_COPY_LOCATION(rdata_00895264), 0x00485990u>);
