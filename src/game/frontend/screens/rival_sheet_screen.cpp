#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/rival_sheet_screen.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str {
unsigned Hash(const char*);
unsigned HashFormatted(const char*, ...);
int FormatIgnoringSize(char*, int, const char*, ...);
}
namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
unsigned NFS_THISCALL MakerLogo_591330(void*);
unsigned NFS_THISCALL SecondaryLogo_591240(void*);
void SetField24_515b90(void*, unsigned);
void SetTagged_515bb0(void*, unsigned);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
int Printf_5252d0(void*, unsigned, const char*, ...);
void* FieldOfNamed_591e90(const char*);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Package(RivalSheetScreen* screen) {
    return static_cast<volatile RivalSheetScreen*>(screen)->base.packageName;
}
#define SHEET_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define SHEET_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
}

struct RivalSheetScreen::Lifetime {
    RivalSheetScreen* volatile screen;
    void* volatile setup;
    volatile unsigned credits = 0;
};
struct RivalSheetScreen::Creation {
    const volatile unsigned* setupCell;
    void* volatile block = nullptr;
    RivalSheetScreen* volatile result = nullptr;
    volatile bool armed = false;
};

void RivalSheetScreen::ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const unsigned credit = state.credits;
    state.credits = credit - 1;
    if (credit == 2) state.screen->reader.Destroy();
    if (credit == 1) state.screen->base.Destroy();
}
void RivalSheetScreen::ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credits == 0) return;
    // The base remains protected if the reader cleanup itself throws.
    platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseLifetime, payload);
    ReleaseLifetime(payload);
}
void RivalSheetScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ConstructBaseScreen_586290(screen, state.setup);
    state.credits = 1;
    static_cast<volatile RivalSheetScreen*>(screen)->base.table = NFS_AT(rdata_008B7314, 8);
    screen->reader.Initialize(Field<void*>(state.setup, 0), 0);
    state.credits = 2;
    if (widescreen::UseRetailWidescreenAssets()) PublishWide(screen);
    void* const record = Field<void*>(state.setup, 8);
    screen->record = record;
    ConfigureContent(screen, record);
    state.credits = 0;
}
RivalSheetScreen* RivalSheetScreen::InitializeArguments(RivalSheetScreen* screen,
                                                       const volatile unsigned* cell) {
    // Native EBX holds the incoming setup pointer before the base callback.
    Lifetime state{screen, reinterpret_cast<void*>(*cell)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseLifetime, &state);
    return state.screen;
}
RivalSheetScreen* NFS_THISCALL RivalSheetScreen::Initialize(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SHEET_PUSH("%%eax") SHEET_PUSH("%%ecx")
        "call %P[entry]\n\t" SHEET_ADD("8") "ret $4"
        : : [entry] "i"(&InitializeArguments) : "memory");
}
void RivalSheetScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile RivalSheetScreen*>(screen)->base.table = NFS_AT(rdata_008B7314, 8);
    state.credits = 1;
    screen->reader.Destroy();
    state.credits = 0;
    screen->base.Destroy();
}
void NFS_THISCALL RivalSheetScreen::Destroy(RivalSheetScreen* incoming) {
    Lifetime state{incoming, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseLifetime, &state);
}

void RivalSheetScreen::ConfigureContent(RivalSheetScreen* incoming, void* record) {
    RivalSheetScreen* volatile screen = incoming;
    if (record != nullptr) {
        const unsigned count = Global<unsigned>(NFS_AT(bss_009B9E88));
        if (count != 0) ConfigureRival(screen, count);
        else ConfigureLogos(screen, record);
    }
    ConfigureTags(screen);
}
void RivalSheetScreen::ConfigureRival(RivalSheetScreen* incoming, unsigned count) {
    RivalSheetScreen* volatile screen = incoming;
    char caption[0x20];
    PublishCaption(screen, caption, count);
    const char* const package = Package(screen);
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), 0x89d0649cu,
        package, 0);
    void* const widget = PublishCountAndName(screen);
    screen->reader.SetRival(
        Global<unsigned>(NFS_AT(bss_009B9E88)), nullptr, widget, nullptr);
}
void RivalSheetScreen::ConfigureLogos(RivalSheetScreen* incoming, void* record) {
    RivalSheetScreen* volatile screen = incoming;
    // Each package is held before its logo callback; the second record is fresh.
    const char* volatile package = Package(screen);
    const unsigned front = MakerLogo_591330(record);
    SetWidgetWord(package, 0x3e01ad1du, front);
    void* const currentRecord = screen->record;
    package = Package(screen);
    const unsigned back = SecondaryLogo_591240(currentRecord);
    SetWidgetWord(package, 0xb05dd708u, back);
    screen->reader.SetRival(1, nullptr, nullptr, nullptr);
}
void RivalSheetScreen::ConfigureTags(RivalSheetScreen* incoming) {
    RivalSheetScreen* volatile screen = incoming;
    SetWidgetTag(Package(screen), 0x66be0542u, 0xfbb0b78eu);
    SetWidgetTag(Package(screen), 0x5bcu, 0x5bcu);
    SetWidgetTag(Package(screen), 0x682u, 0x682u);
}
void NFS_THISCALL RivalSheetScreen::Notify(RivalSheetScreen* incoming, unsigned message,
                                         unsigned, unsigned, unsigned) {
    RivalSheetScreen* volatile screen = incoming;
    if (message != 0x406415e3u && message != 0x911ab364u) return;
    void* const payload = Global<void*>(NFS_AT(bss_009B9E80));
    auto* const name = Global<unsigned char*>(NFS_AT(data_00905E34));
    ::nfs::frontend::ScreenPackageStack::Switch(Global<void*>(NFS_AT(publishedFrontendController)), name, payload, nullptr, 0);
    if (Global<unsigned>(NFS_AT(bss_009B9E88)) != 0) {
        Field<unsigned>(screen->record, 0) = 0xffffffffu;
        void* const field = FieldOfNamed_591e90(reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
        void* const garage = Field<void*>(field, 0x34);
        if (garage != nullptr) Field<unsigned>(garage, 0x574) = 0;
    }
    Global<unsigned>(NFS_AT(bss_009B9E80)) = 0;
    Global<unsigned>(NFS_AT(bss_009B9E88)) = 0;
}

// These kernels preserve only the callback-visible pending packets.
void RivalSheetScreen::PublishWide(RivalSheetScreen*) {
    asm volatile(SHEET_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        "movl 8(%%esp), %%eax\n\tmovl 16(%%eax), %%eax\n\tmovl %[shell], %%esi\n\t"
        SHEET_PUSH("$0") SHEET_PUSH("%%eax") SHEET_PUSH("%[text]")
        "call %P[hash]\n\t" SHEET_ADD("4") SHEET_PUSH("%%eax") "movl %%esi, %%ecx\n\t"
        "call " NFS_ASM_CODE(5336208) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [shell] "m"(*reinterpret_cast<void**>(NFS_AT(publishedFrontendController))),
            [text] "i"(NFS_AT(rdata_008A17E0)), [hash] "i"(&nfs::str::Hash) : "memory");
}
void RivalSheetScreen::PublishCaption(RivalSheetScreen*, char*, unsigned) {
    asm volatile(SHEET_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        SHEET_PUSH("%%ebx") ".cfi_offset 3, -12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl 16(%%esp), %%ebx\n\t"
        SHEET_PUSH("20(%%esp)") SHEET_PUSH("$0x3a64de21")
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t" SHEET_ADD("4")
        SHEET_PUSH("%%eax") SHEET_PUSH("$0x20") SHEET_PUSH("%%ebx")
        "call %P[format]\n\tmovl 16(%%esi), %%eax\n\t"
        SHEET_PUSH("%%ebx") SHEET_PUSH("%[percent]") SHEET_PUSH("$0x242657ce") SHEET_PUSH("%%eax")
        "call %P[print]\n\t" SHEET_ADD("32")
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [format] "i"(&nfs::str::FormatIgnoringSize), [print] "i"(&Printf_5252d0),
            [percent] "i"(NFS_AT(singleStringFormat)) : "memory");
}
void* RivalSheetScreen::PublishCountAndName(RivalSheetScreen*) {
    asm volatile(SHEET_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
        SHEET_PUSH("%%ebx") ".cfi_offset 3, -12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl %[count], %%eax\n\tmovl 16(%%esi), %%edx\n\t"
        SHEET_PUSH("%%eax") SHEET_PUSH("$" NFS_ASM_AT(rdata_0089D748, +0x0, 0x0089d748) "+0x1c") SHEET_PUSH("$0xb695a891") SHEET_PUSH("%%edx")
        "call %P[print]\n\tmovl %[count], %%eax\n\tmovl 16(%%esi), %%ebx\n\t"
        SHEET_PUSH("%%eax") SHEET_PUSH("$" NFS_ASM_AT(rdata_0089D748, +0x0, 0x0089d748)) "call %P[hash]\n\t"
        SHEET_PUSH("%%eax") SHEET_PUSH("$0x7ac3d0c9") SHEET_PUSH("%%ebx") "call %P[language]\n\t"
        "movl 16(%%esi), %%eax\n\t" SHEET_PUSH("$0xf5a2a087") SHEET_PUSH("%%eax")
        "call %P[select]\n\t" SHEET_ADD("44") "movl %%eax, 0x30(%%esi)\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [count] "m"(*reinterpret_cast<unsigned*>(NFS_AT(bss_009B9E88))),
            [print] "i"(&Printf_5252d0), [hash] "i"(&nfs::str::HashFormatted),
            [language] "i"(&::nfs::frontend::language::SetObjectTextKey), [select] "i"(&SelectNodeOfKind1_5251a0) : "memory");
}
void RivalSheetScreen::SetWidgetWord(const char*, unsigned, unsigned) {
    asm volatile(SHEET_PUSH("12(%%esp)") SHEET_PUSH("12(%%esp)") SHEET_PUSH("12(%%esp)")
        "call %P[select]\n\t" SHEET_ADD("8") SHEET_PUSH("%%eax")
        "call %P[store]\n\t" SHEET_ADD("8") "ret"
        : : [select] "i"(&SelectNodeOfKind1_5251a0), [store] "i"(&SetField24_515b90) : "memory");
}
void RivalSheetScreen::SetWidgetTag(const char*, unsigned, unsigned) {
    asm volatile(SHEET_PUSH("12(%%esp)") SHEET_PUSH("12(%%esp)") SHEET_PUSH("12(%%esp)")
        "call %P[select]\n\t" SHEET_ADD("8") SHEET_PUSH("%%eax")
        "call %P[store]\n\t" SHEET_ADD("8") "ret"
        : : [select] "i"(&SelectNodeOfKind1_5251a0), [store] "i"(&SetTagged_515bb0) : "memory");
}

void RivalSheetScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(0x6cu);
    state.armed = true;
    void* const block = state.block;
    if (block != nullptr) state.result = Initialize(block, reinterpret_cast<void*>(*state.setupCell));
    state.armed = false;
}
void RivalSheetScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
RivalSheetScreen* RivalSheetScreen::CreateArguments(const volatile unsigned* cell) {
    Creation state{cell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
RivalSheetScreen* RivalSheetScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SHEET_PUSH("%%eax") "call %P[entry]\n\t"
        SHEET_ADD("4") "ret" : : [entry] "i"(&CreateArguments) : "memory");
}
RivalSheetScreen* RivalSheetScreen::DeleteArguments(RivalSheetScreen* screen,
                                                  const volatile unsigned char* cell) {
    RivalSheetScreen* volatile held = screen;
    Destroy(held);
    if ((*cell & 1u) != 0) CodeAt<void(void*)>(0x00652b00u)(held);
    return held;
}
RivalSheetScreen* NFS_THISCALL RivalSheetScreen::Delete(RivalSheetScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SHEET_PUSH("%%eax") SHEET_PUSH("%%ecx")
        "call %P[entry]\n\t" SHEET_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}

__attribute__((naked, noipa)) void* NFS_THISCALL ConstructRivalScreen_7a4680(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&RivalSheetScreen::Initialize) : "memory");
}
}  // namespace nfs::frontend
namespace nfs::sweep51 {
__attribute__((naked, noipa)) void NFS_THISCALL Handle_7a48f0(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&nfs::frontend::RivalSheetScreen::Notify) : "memory");
}
}  // namespace nfs::sweep51
NFS_BIND_CODE(0x007a4680, nfs::frontend::ConstructRivalScreen_7a4680);
NFS_DIAGNOSTIC_CODE(0x007a4680, nfs::frontend::ConstructRivalScreen_7a4680);
NFS_BIND_CODE(0x007a4890, nfs::frontend::RivalSheetScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x007a4890, nfs::frontend::RivalSheetScreen::Destroy);
NFS_BIND_CODE(0x007a48f0, nfs::sweep51::Handle_7a48f0);
NFS_DIAGNOSTIC_CODE(0x007a48f0, nfs::sweep51::Handle_7a48f0);
NFS_BIND_CODE(0x007aea90, nfs::frontend::RivalSheetScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x007aea90, nfs::frontend::RivalSheetScreen::Delete);
NFS_BIND_CODE(0x00570d20, nfs::frontend::RivalSheetScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570d20, nfs::frontend::RivalSheetScreen::Create);

#undef SHEET_PUSH
#undef SHEET_ADD
