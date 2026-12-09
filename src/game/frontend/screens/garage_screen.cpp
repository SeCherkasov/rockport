#include "game/frontend/widgets/two_stage_slider.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/garage/custom_hud_texture_packs.h"
#include "game/containers/linked_list.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/garage_screen.h"
#include "game/frontend/widgets/slider_control.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void MarkSubtree(void*);
void NFS_THISCALL Bind_7b4d70(void*);
void NFS_THISCALL Commit_58ffa0(void*, int);
void* FieldOfNamed_591e90(const char*);
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
void* SelectNodeOfKind2_5251e0(const char*, const void*);
}
namespace nfs::sweep51 { void NFS_THISCALL Announce_7ad640(void*); }

namespace nfs::frontend {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
void* Profile() { return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)); }
const char* Package(GarageScreen* screen) {
    return static_cast<volatile GarageScreen*>(screen)->base.packageName;
}
using PostFn = void(const char*, unsigned, unsigned);
void Free(void* block) { CodeAt<void(void*)>(0x00652b00u)(block); }
#define GARAGE_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define GARAGE_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define GARAGE_SAVE_ESI GARAGE_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define GARAGE_RESTORE_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
}
struct GarageScreen::Lifetime {
    GarageScreen* screen;
    void* owner;
    volatile unsigned credits = 0;
};
struct GarageScreen::Creation {
    const volatile unsigned* ownerCell;
    void* volatile allocation = nullptr;
    GarageScreen* volatile result = nullptr;
    volatile bool armed = false;
};
struct GarageScreen::ProfileSnapshot { void* profile; unsigned char flags; };

void GarageScreen::ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const unsigned credit = state.credits;
    state.credits = credit - 1;
    auto* const screen = state.screen;
    if (credit >= 5) reinterpret_cast<TwoStageSlider*>(&screen->details[credit - 5])->Destroy();
    else if (credit == 4) screen->panel.Destroy();
    else if (credit == 3) screen->textures.Destroy();
    else if (credit == 2) reinterpret_cast<::nfs::containers::RingLinks*>(&screen->entries)->ClearRuntimeNodes();
    else if (credit == 1) screen->base.Destroy();
}
void GarageScreen::ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credits == 0) return;
    // Each native predecessor remains live if a member cleanup itself throws.
    platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseLifetime, payload);
    ReleaseLifetime(payload);
}
void GarageScreen::InitializeStorage(Lifetime& state) {
    auto* const screen = state.screen;
    CodeAt<void NFS_THISCALL(void*, void*)>(0x00586290u)(screen, state.owner);
    static_cast<volatile GarageScreen*>(screen)->base.table = NFS_AT(rdata_008B7DF8, 0x44);
    state.credits = 1;
    screen->entries.next = &screen->entries;
    screen->entries.previous = &screen->entries;
    screen->entryCount = 0;
    const char* const package = Package(screen);
    for (auto& widget : screen->widgets) widget = nullptr;
    screen->selected = -1;
    const unsigned port = Field<unsigned char>(state.owner, 9);
    screen->textures.table = NFS_AT(rdata_008B72AC, 8);
    screen->textures.port = port;
    screen->textures.handle = 0;
    screen->textures.package = package;
    screen->textures.flag18 = 0;
    screen->textures.word4 = 0;
    screen->textures.word8 = 0;
    auto* const panel = static_cast<volatile HeatLevelMeter*>(&screen->panel);
    panel->table = NFS_AT(rdata_008B7240, 4);
    panel->minimumWord = 0;
    panel->maximumWord = 0x3f800000;
    panel->valueWord = 0;
    panel->targetWord = 0;
    panel->previousTargetWord = 0;
    panel->unk_18 = 5;
    panel->unk_1c = 0;
    panel->indicatorObject = nullptr;
    for (auto& led : panel->leds) led = nullptr;
    // Native jumps from state 0 to state 3: ring/texture credits are dormant
    // normal stages, but still participate in the unwind predecessor chain.
    state.credits = 4;
    reinterpret_cast<SliderControl*>(&screen->details[0])->Initialize();
    screen->details[0].table = NFS_AT(rdata_0089B070, 0x28);
    state.credits = 5;
    reinterpret_cast<SliderControl*>(&screen->details[1])->Initialize();
    screen->details[1].table = NFS_AT(rdata_0089B070, 0x28);
    state.credits = 6;
    reinterpret_cast<SliderControl*>(&screen->details[2])->Initialize();
    screen->details[2].table = NFS_AT(rdata_0089B070, 0x28);
    screen->flag1A4 = 0;
    screen->flag1A5 = 0;
    screen->mode = Field<unsigned>(state.owner, 8) & 0xffu;
    state.credits = 7;
    screen->word1AC = 0;
    screen->word1B0 = 0;
    screen->entryCount = 0;
}
void GarageScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    InitializeStorage(state);
    ProfileSnapshot profile;
    CacheWidgets(state.screen, &profile);
    ConfigureProfile(state.screen, profile);
    state.credits = 0;
}
GarageScreen* NFS_THISCALL GarageScreen::Initialize(GarageScreen* screen, void* owner) {
    // Native holds the incoming owner pointer across base/member callbacks.
    Lifetime state{screen, owner};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseLifetime, &state);
    return state.screen;
}
void GarageScreen::ConfigureProfile(GarageScreen* screen, const ProfileSnapshot& initial) {
    void* profile = initial.profile;
    if ((initial.flags & 4u) != 0 && Field<unsigned char>(profile) == 2) {
        if (screen->mode == 0) {
            CustomHudTexturePacks::Instance().attributeTableIndex = 0;
            CodeAt<PostFn>(0x00525220u)(Package(screen), 0xe3fe27feu, 0x7b070984u);
            Named<void NFS_THISCALL(void*, int)>(&Commit_58ffa0)(Profile(), 1);
        } else {
            CustomHudTexturePacks::Instance().attributeTableIndex = 1;
            cFrontendDatabase::EnsureProfile(static_cast<cFrontendDatabase*>(profile), 1);
            CodeAt<PostFn>(0x00525220u)(Package(screen), 0xe3fe27feu, 0x7b070985u);
        }
        profile = Profile();
    } else {
        CustomHudTexturePacks::Instance().attributeTableIndex = 0;
    }
    if ((Field<unsigned>(profile, 0x12c) & 0x8000u) == 0) profile = MarkFour(screen);
    const unsigned flags = Field<unsigned>(profile, 0x12c);
    if ((flags & (8u | 0x40u)) != 0) profile = MarkTwo(screen);
    if ((Field<unsigned char>(profile, 0x12c) & 1u) != 0 &&
        (Field<unsigned>(profile, 0x12c) & 0x8000u) == 0)
        Named<void NFS_THISCALL(void*)>(&nfs::sweep51::Announce_7ad640)(&screen->textures);
    Named<void NFS_THISCALL(void*)>(&Bind_7b4d70)(screen);
    static_cast<volatile GarageScreen*>(screen)->base.field_20 = 1;
    PrepareForMode(screen);
    void* const last = Profile();
    if ((Field<unsigned char>(last, 0x12c) & 1u) == 0 ||
        (Field<unsigned>(last, 0x12c) & 0x8000u) == 0) {
        void* const field = Named<void*(const char*)>(&FieldOfNamed_591e90)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
        Field<unsigned char>(field, 0x58) = 0;
    }
}

void GarageScreen::CacheWidgets(GarageScreen*, ProfileSnapshot*) {
    asm volatile(GARAGE_SAVE_ESI GARAGE_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl 16(%%esp), %%edi\n\t"
        "movl 0x10(%%esi), %%eax\n\t" GARAGE_PUSH("$0x3e01ad1d") GARAGE_PUSH("%%eax")
        "call %P[kind1]\n\tmovl %%eax, 0x3c(%%esi)\n\t"
        "movl 0x10(%%esi), %%eax\n\t" GARAGE_PUSH("$0xb05dd708") GARAGE_PUSH("%%eax")
        "call %P[kind1]\n\tmovl %%eax, 0x40(%%esi)\n\t"
        "movl 0x10(%%esi), %%eax\n\t" GARAGE_PUSH("$0xd6d32016") GARAGE_PUSH("%%eax")
        "call %P[kind2]\n\tmovl %%eax, 0x44(%%esi)\n\t"
        "movl 0x10(%%esi), %%eax\n\t" GARAGE_PUSH("$0x79d6e45c") GARAGE_PUSH("%%eax")
        "call %P[kind2]\n\tmovl %%eax, 0x48(%%esi)\n\t"
        "movl 0x10(%%esi), %%eax\n\t" GARAGE_PUSH("$0x5ba2f765") GARAGE_PUSH("%%eax")
        "call %P[kind2]\n\tmovl %%eax, 0x4c(%%esi)\n\t"
        "movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%eax\n\tmovb 0x12c(%%eax), %%cl\n\t"
        "movl %%eax, (%%edi)\n\tmovb %%cl, 4(%%edi)\n\t" GARAGE_ADD("40")
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t" GARAGE_RESTORE_ESI "ret"
        : : [kind1] "i"(&SelectNodeOfKind1_5251a0), [kind2] "i"(&SelectNodeOfKind2_5251e0) : "memory");
}
#define GARAGE_MARK(key) "movl 0x10(%%esi), %%eax\n\t" GARAGE_PUSH("$" key) GARAGE_PUSH("%%eax") \
    "call %P[select]\n\t" GARAGE_PUSH("%%eax") "call %P[mark]\n\t"
void* GarageScreen::MarkFour(GarageScreen*) {
    asm volatile(GARAGE_SAVE_ESI "movl 8(%%esp), %%esi\n\t"
        GARAGE_MARK("0x19398802") GARAGE_MARK("0x1930b057")
        GARAGE_MARK("0x20d113dc") GARAGE_MARK("0x20c83c31")
        "movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%eax\n\t" GARAGE_ADD("48") GARAGE_RESTORE_ESI "ret"
        : : [select] "i"(&SelectByName), [mark] "i"(&MarkSubtree) : "memory");
}
void* GarageScreen::MarkTwo(GarageScreen*) {
    asm volatile(GARAGE_SAVE_ESI "movl 8(%%esp), %%esi\n\t"
        GARAGE_MARK("0x0e9ed0a2") GARAGE_MARK("0x18a4384f")
        "movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%eax\n\t" GARAGE_ADD("24") GARAGE_RESTORE_ESI "ret"
        : : [select] "i"(&SelectByName), [mark] "i"(&MarkSubtree) : "memory");
}
#undef GARAGE_MARK

void GarageScreen::EmptyEntries(GarageScreen* screen) {
    GarageRingLink* const head = &screen->entries;
    GarageRingLink* node = head->next;
    while (node != head) {
        GarageRingLink* const next = node->next;
        GarageRingLink* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        Free(node);
        node = head->next;
    }
}
void GarageScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile GarageScreen*>(screen)->base.table = NFS_AT(rdata_008B7DF8, 0x44);
    screen->details[2].table = NFS_AT(rdata_0089B070);
    screen->details[1].table = NFS_AT(rdata_0089B070);
    screen->details[0].table = NFS_AT(rdata_0089B070);
    static_cast<volatile HeatLevelMeter*>(&screen->panel)->table = NFS_AT(rdata_008B7240, 4);
    const unsigned heldHandle = screen->textures.handle;
    state.credits = 2;
    screen->textures.table = NFS_AT(rdata_008B72AC, 8);
    if (heldHandle != 0) {
        ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&heldHandle, 1);
        screen->textures.handle = 0;
    }
    EmptyEntries(screen);
    state.credits = 0;
    screen->base.Destroy();
}
void NFS_THISCALL GarageScreen::Destroy(GarageScreen* screen) {
    Lifetime state{screen, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseLifetime, &state);
}
GarageScreen* GarageScreen::DeleteArguments(GarageScreen* screen, const volatile unsigned char* flags) {
    GarageScreen* volatile held = screen;
    Destroy(held);
    if ((*flags & 1u) != 0) Free(held);
    return held;
}
GarageScreen* NFS_THISCALL GarageScreen::Delete(GarageScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" GARAGE_PUSH("%%eax") GARAGE_PUSH("%%ecx")
        "call %P[entry]\n\t" GARAGE_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}
void GarageScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(0x1b4);
    state.armed = true;
    void* const raw = state.allocation;
    if (raw != nullptr) state.result = Initialize(static_cast<GarageScreen*>(raw),
        reinterpret_cast<void*>(*state.ownerCell));
    state.armed = false;
}
void GarageScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.allocation);
}
GarageScreen* GarageScreen::CreateArguments(const volatile unsigned* cell) {
    Creation state{cell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
GarageScreen* GarageScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" GARAGE_PUSH("%%eax") "call %P[entry]\n\t"
        GARAGE_ADD("4") "ret" : : [entry] "i"(&CreateArguments) : "memory");
}

void* NFS_THISCALL ConstructGarageScreen_7c2ba0(void* self, void* owner) {
    return GarageScreen::Initialize(static_cast<GarageScreen*>(self), owner);
}
void NFS_THISCALL Destroy_7baa30(void* self) { GarageScreen::Destroy(static_cast<GarageScreen*>(self)); }
}  // namespace nfs::frontend
NFS_BIND_CODE(0x007c2ba0, nfs::frontend::ConstructGarageScreen_7c2ba0);
NFS_DIAGNOSTIC_CODE(0x007c2ba0, nfs::frontend::ConstructGarageScreen_7c2ba0);
NFS_BIND_CODE(0x007baa30, nfs::frontend::Destroy_7baa30);
NFS_DIAGNOSTIC_CODE(0x007baa30, nfs::frontend::Destroy_7baa30);
NFS_BIND_CODE(0x007bf790, nfs::frontend::GarageScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x007bf790, nfs::frontend::GarageScreen::Delete);
NFS_BIND_CODE(0x00570c00, nfs::frontend::GarageScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570c00, nfs::frontend::GarageScreen::Create);

#undef GARAGE_PUSH
#undef GARAGE_ADD
#undef GARAGE_SAVE_ESI
#undef GARAGE_RESTORE_ESI
