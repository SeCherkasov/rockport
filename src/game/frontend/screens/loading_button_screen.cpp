#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/loading_button_screen.h"
#include "game/frontend/screens/loading_button_keys.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/frontend/screens/base_screen.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::frontend {
namespace {

template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
void* FrontendState() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
}

// These kernels keep only the native outgoing packets across callbacks.
#define LB_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define LB_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define LB_SAVE \
    LB_PUSH("%%ebx") ".cfi_offset 3,-8\n\t" \
    LB_PUSH("%%ebp") ".cfi_offset 5,-12\n\t" \
    LB_PUSH("%%esi") ".cfi_offset 6,-16\n\t" \
    LB_PUSH("%%edi") ".cfi_offset 7,-20\n\t"
#define LB_RESTORE \
    "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t" \
    "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t" \
    "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t" \
    "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"

// 58F0B0..D1: package precedes registry, and name/zero survive Hash.
__attribute__((naked, noipa)) void ApplyWidescreen(LoadingButtonScreen*) {
    asm volatile(
        LB_PUSH("%%edi") ".cfi_offset 7,-8\n\t"
        "movl 8(%%esp), %%eax\n\tmovl 0x10(%%eax), %%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %%edi\n\t"
        LB_PUSH("$0") LB_PUSH("%%eax") LB_PUSH("$" NFS_ASM_AT(rdata_008A17E0, +0x0, 0x008a17e0))
        "call " NFS_ASM_CODE(4590576) "\n\t" LB_ADD("4")
        LB_PUSH("%%eax") "movl %%edi, %%ecx\n\t"
        "call " NFS_ASM_CODE(5336208) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}

// 58F0D2..EA: all four selection words precede the +30 store.
__attribute__((naked, noipa)) void SelectButtonChild(LoadingButtonScreen*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 0x10(%%eax), %%ecx\n\t"
        LB_PUSH("$1") LB_PUSH("$0x16a259") LB_PUSH("$0x3248e720") LB_PUSH("%%ecx")
        "movl $0, 0x30(%%eax)\n\tcall " NFS_ASM_CODE(5392672) "\n\t"
        LB_ADD("16") "ret" : : : "memory");
}

// 58F0F7..130: SetField24's two words remain under the five registration
// words. The overwritten scratch is the original constructor argument.
__attribute__((naked, noipa)) void RegisterTexture(
        LoadingButtonScreen*, volatile unsigned*) {
    asm volatile(
        LB_SAVE
        "movl 20(%%esp), %%esi\n\tmovl 24(%%esp), %%edi\n\t"
        "movl 0x10(%%esi), %%eax\n\t"
        LB_PUSH("$0") LB_PUSH("$0x922a39c4") LB_PUSH("%%eax")
        "movl $0, 0x34(%%esi)\n\tcall " NFS_ASM_CODE(5394848) "\n\t" LB_ADD("8")
        LB_PUSH("%%eax") "call " NFS_ASM_CODE(5331856) "\n\t"
        "movl 0x34(%%esi), %%edx\n\t"
        LB_PUSH("$0") LB_PUSH("%%esi") LB_PUSH("$" NFS_ASM_CODE(5681504))
        LB_PUSH("$1") LB_PUSH("%%edi")
        "movl %%edx, (%%edi)\n\tcall " NFS_ASM_CODE(5278480) "\n\t"
        LB_ADD("28") LB_RESTORE "ret" : : : "memory");
}

// 57E19D..AE: package is already pending when the shell is read.
__attribute__((naked, noipa)) void RequestButtonContent(LoadingButtonScreen*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 0x10(%%eax), %%eax\n\t"
        LB_PUSH("$0") LB_PUSH("%%eax")
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %%ecx\n\t"
        LB_PUSH("$0xde511657") "call " NFS_ASM_CODE(5336208) "\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret" : : : "memory");
}

struct ButtonRow {
    char name[0x20];
    unsigned labelKey;
    unsigned buttonKey;
    unsigned languageKey;
    const char* package;
};
static_assert(offsetof(ButtonRow, labelKey) == 0x20);
static_assert(offsetof(ButtonRow, package) == 0x2c);

// Both print packets and hash arguments stay pending until the table word
// and package have been sampled. The same 32-byte name buffer is reused.
__attribute__((naked, noipa)) void ReadButtonRow(
        LoadingButtonScreen*, ButtonRow*, unsigned, const volatile unsigned*) {
    asm volatile(
        LB_SAVE
        "movl 20(%%esp), %%esi\n\tmovl 24(%%esp), %%edi\n\t"
        "movl 28(%%esp), %%ebx\n\t"
        LB_PUSH("%%ebx") LB_PUSH("$" NFS_ASM_AT(rdata_008A0FB0, +0x0, 0x008a0fb0)) LB_PUSH("$0x20") LB_PUSH("%%edi")
        "call " NFS_ASM_CODE(5332512) "\n\t"
        LB_PUSH("%%edi") "call " NFS_ASM_CODE(5960128) "\n\tmovl %%eax, %%ebp\n\t"
        LB_PUSH("%%ebx") LB_PUSH("$" NFS_ASM_AT(rdata_0089D408, +0x0, 0x0089d408)) LB_PUSH("$0x20") LB_PUSH("%%edi")
        "call " NFS_ASM_CODE(5332512) "\n\t"
        LB_PUSH("%%edi") "call " NFS_ASM_CODE(5960128) "\n\t"
        "movl 0x48(%%esp), %%ecx\n\tmovl (%%ecx), %%ecx\n\t"
        "movl 0x10(%%esi), %%edx\n\t" LB_ADD("40")
        "movl %%ebp, 0x20(%%edi)\n\tmovl %%eax, 0x24(%%edi)\n\t"
        "movl %%ecx, 0x28(%%edi)\n\tmovl %%edx, 0x2c(%%edi)\n\t"
        LB_RESTORE "ret" : : : "memory");
}

// 57E228..26E: the label selection words survive the later subtree calls;
// only the first selection uses the held package. Later ones read it fresh.
__attribute__((naked, noipa)) void PublishButtonRow(LoadingButtonScreen*, const ButtonRow*) {
    asm volatile(
        LB_SAVE
        "movl 20(%%esp), %%esi\n\tmovl 24(%%esp), %%eax\n\t"
        "movl 0x20(%%eax), %%edi\n\tmovl 0x24(%%eax), %%ebp\n\t"
        "movl 0x28(%%eax), %%ebx\n\tmovl 0x2c(%%eax), %%eax\n\t"
        LB_PUSH("%%edi") LB_PUSH("%%eax") "call " NFS_ASM_CODE(5392464) "\n\t"
        "testl %%ebx, %%ebx\n\t" LB_PUSH("%%eax") "jz 1f\n\t"
        "call " NFS_ASM_CODE(5328064) "\n\tmovl 0x10(%%esi), %%ecx\n\t"
        LB_PUSH("%%ebx") LB_PUSH("%%edi") LB_PUSH("%%ecx") "call " NFS_ASM_CODE(5394976) "\n\t"
        "movl 0x10(%%esi), %%eax\n\t" LB_PUSH("%%ebp") LB_PUSH("%%eax")
        "call " NFS_ASM_CODE(5392464) "\n\t" LB_PUSH("%%eax")
        "call " NFS_ASM_CODE(5328064) "\n\t" LB_ADD("36") "jmp 2f\n\t"
        // Branches converge at the same CFA despite different packet counts.
        ".cfi_remember_state\n\t1:\n\t.cfi_adjust_cfa_offset 12\n\t"
        "call " NFS_ASM_CODE(5327984) "\n\tmovl 0x10(%%esi), %%eax\n\t"
        LB_PUSH("%%ebp") LB_PUSH("%%eax") "call " NFS_ASM_CODE(5392464) "\n\t"
        LB_PUSH("%%eax") "call " NFS_ASM_CODE(5327984) "\n\t" LB_ADD("24")
        ".cfi_restore_state\n\t2:\n\t" LB_RESTORE "ret" : : : "memory");
}

// The setter's value is pending before selection. After the setter, the first
// final-mark package is read before removing its two words (57E2DE..E1).
__attribute__((naked, noipa)) const char* PublishPlatformIcon(
        LoadingButtonScreen*, unsigned, unsigned) {
    asm volatile(
        LB_PUSH("%%ebx") ".cfi_offset 3,-8\n\t"
        LB_PUSH("%%esi") ".cfi_offset 6,-12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl 16(%%esp), %%edx\n\t"
        "movl 20(%%esp), %%ebx\n\tmovl 0x10(%%esi), %%eax\n\t"
        LB_PUSH("%%edx") LB_PUSH("$0x4592229c") LB_PUSH("%%eax")
        "call " NFS_ASM_CODE(5394848) "\n\t" LB_ADD("8")
        LB_PUSH("%%eax")
        "call *%%ebx\n\tmovl 0x10(%%esi), %%eax\n\t" LB_ADD("8")
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}

// All three selection/mark packets remain through the final mark.
__attribute__((naked, noipa)) void MarkButtonSubtrees(LoadingButtonScreen*, const char*) {
    asm volatile(
        LB_PUSH("%%esi") ".cfi_offset 6,-8\n\tmovl 8(%%esp), %%esi\n\t"
        "movl 12(%%esp), %%eax\n\t" LB_PUSH("$0xf274b86") LB_PUSH("%%eax")
        "call " NFS_ASM_CODE(5392464) "\n\t" LB_PUSH("%%eax") "call " NFS_ASM_CODE(5327984) "\n\t"
        "movl 0x10(%%esi), %%eax\n\t" LB_PUSH("$0x673d77bc") LB_PUSH("%%eax")
        "call " NFS_ASM_CODE(5392464) "\n\t" LB_PUSH("%%eax") "call " NFS_ASM_CODE(5327984) "\n\t"
        "movl 0x10(%%esi), %%eax\n\t" LB_PUSH("$0x351ae442") LB_PUSH("%%eax")
        "call " NFS_ASM_CODE(5392464) "\n\t" LB_PUSH("%%eax") "call " NFS_ASM_CODE(5327984) "\n\t"
        LB_ADD("36") "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}

#undef LB_RESTORE
#undef LB_SAVE
#undef LB_ADD
#undef LB_PUSH

struct Lifetime {
    LoadingButtonScreen* screen;
    volatile unsigned* setupCell;
    volatile int stage = -1;
};
void ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage == 0) {
        state.stage = -1;
        reinterpret_cast<BaseScreen*>(state.screen)->Destroy();
    }
}
__attribute__((noipa)) LoadingButtonScreen* NFS_THISCALL InitializeEntry(
        void* self, volatile unsigned& setupCell) {
    return static_cast<LoadingButtonScreen*>(self)->Initialize(setupCell);
}
}

LoadingButtonScreen* LoadingButtonScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, &setupCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile LoadingButtonScreen*>(screen);
        reinterpret_cast<BaseScreen*>(screen)->Initialize(
            reinterpret_cast<void*>(*state.setupCell));
        state.stage = 0;
        fields->table = NFS_AT(rdata_008A0F98, 0xc);
        fields->unk_2c = 0;
        if (widescreen::UseRetailWidescreenAssets()) ApplyWidescreen(screen);
        SelectButtonChild(screen);
        fields->textureKey = 0;
        screen->RefreshButtons();
        RegisterTexture(screen, state.setupCell);
        state.stage = -1;
    }, ReleaseBase, &state);
    return this;
}

void LoadingButtonScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile LoadingButtonScreen*>(state.screen);
        fields->table = NFS_AT(rdata_008A0F98, 0xc);
        unsigned key = fields->textureKey;
        const bool hasTexture = key != 0;
        state.stage = 0;
        if (hasTexture)
            ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&key, 1);
        state.stage = -1;
        reinterpret_cast<BaseScreen*>(state.screen)->Destroy();
    }, ReleaseBase, &state);
}

void LoadingButtonScreen::RefreshButtons() {
    if ((Field<unsigned char>(FrontendState(), 0x12c) & 1u) == 0)
        RequestButtonContent(this);

    const unsigned column = Field<unsigned>(Field<void*>(FrontendState(), 0x10), 0x88);
    ButtonRow row;
    for (unsigned index = 0; index < LoadingButtonKeys::rows; ++index) {
        ReadButtonRow(this, &row, index + 1, LoadingButtonKeys::Cell(index, column));
        PublishButtonRow(this, &row);
    }

    const unsigned char alternate = Field<unsigned char>(
        Field<void*>(FrontendState(), 0x10), 0x87);
    const char* const firstPackage = PublishPlatformIcon(
        this, alternate != 0 ? 0x00148e38u : 0x0b30961bu,
        alternate != 0 ? CodeAddress<unsigned>(0x00515b90u) : CodeAddress<unsigned>(0x00515bb0u));
    MarkButtonSubtrees(this, firstPackage);
}

__attribute__((naked)) void* NFS_THISCALL ConstructButtonScreen_58f070(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[entry]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                 : : [entry] "i"(&InitializeEntry) : "memory");
}
void NFS_THISCALL Destroy_57e110(void* self) {
    static_cast<LoadingButtonScreen*>(self)->Destroy();
}
void NFS_THISCALL RefreshButtonRows_57e180(void* self) {
    static_cast<LoadingButtonScreen*>(self)->RefreshButtons();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058f070, nfs::frontend::ConstructButtonScreen_58f070);
NFS_DIAGNOSTIC_CODE(0x0058f070, nfs::frontend::ConstructButtonScreen_58f070);
NFS_BIND_CODE(0x0057e110, nfs::frontend::Destroy_57e110);
NFS_DIAGNOSTIC_CODE(0x0057e110, nfs::frontend::Destroy_57e110);
NFS_BIND_CODE(0x0057e180, nfs::frontend::RefreshButtonRows_57e180);
NFS_DIAGNOSTIC_CODE(0x0057e180, nfs::frontend::RefreshButtonRows_57e180);
