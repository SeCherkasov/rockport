#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/widgets/two_stage_slider.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/room_host_screen.h"
#include "game/frontend/widgets/slider_control.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
void NFS_THISCALL Destroy_52c450(void*);
void MarkSubtree(void*);
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void*);
void NFS_THISCALL StepListPointer_5a5540(void*);
unsigned char NFS_THISCALL ScrollNext_5a8c50(void*);
}
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}
namespace nfs::sweep22 {
void NFS_THISCALL DropRing_586d40(void*);
}
namespace nfs::str {
char* Copy(char*, const char*);
int Compare(const char*, const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}

namespace nfs::frontend {
namespace {
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
const char* Package(RoomHostScreen* screen) {
    return Field<const char*>(screen, 0x10);
}
using PlainFn = void NFS_THISCALL(void*);
#define ROOM_CLOBBERS "eax", "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
#define ROOM_PUSH(x) "pushl " x "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define ROOM_ADD(x) "addl $" x ",%%esp\n\t.cfi_adjust_cfa_offset -" x "\n\t"

void* FindWidget(const char* package, unsigned key) {
    if (!package) {
        return nullptr;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(package);
    return owner ? static_cast<FEPackage*>(owner)->FindObjectByHash(key) : nullptr;
}

// These helpers retain only the native outgoing interval; EBP is stable because
// their memory operands address compiler-visible arguments.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
QueueRoom(RoomHostScreen* screen, unsigned message, int target) {
    asm volatile("movl %[self],%%edx\n\tmovl 16(%%edx),%%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl $255\n\tpushl %[target]\n\tpushl %%eax\n\tpushl %[message]\n\t"
        "call " NFS_ASM_CODE(5336032)
        : : [self] "m"(screen), [message] "m"(message), [target] "m"(target)
        : ROOM_CLOBBERS);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
QueueSelection(RoomHostRow* entry) {
    asm volatile("movl " NFS_ASM_AT(data_008F32B0, +0x0, 0x008f32b0) ",%%edx\n\t"
        "movl %[entry],%%eax\n\tmovl 24(%%eax),%%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl $255\n\tpushl $-1\n\tpushl %%edx\n\tpushl %%eax\n\t"
        "call " NFS_ASM_CODE(5336032)
        : : [entry] "m"(entry) : ROOM_CLOBBERS);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
QueueWithLateEngine(const char* package, unsigned message) {
    asm volatile("movl %[package],%%eax\n\t"
        "pushl $255\n\tpushl $-1\n\tpushl %%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl %[message]\n\tcall " NFS_ASM_CODE(5336032)
        : : [package] "m"(package), [message] "m"(message) : ROOM_CLOBBERS);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
QueueLobbyBeforePacket(unsigned message) {
    asm volatile("movl " NFS_ASM_AT(data_008F32B0, +0x0, 0x008f32b0) ",%%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl $255\n\tpushl $-1\n\tpushl %%eax\n\tpushl %[message]\n\t"
        "call " NFS_ASM_CODE(5336032)
        : : [message] "m"(message) : ROOM_CLOBBERS);
}
void __attribute__((naked, noipa)) SelectAndQueueLobby() {
    // Reload the callback's replacement name while SelectByName's words remain
    // pending, then hold it across the next packet's first three words.
    asm volatile("movl " NFS_ASM_AT(data_008F32B0, +0x0, 0x008f32b0) ",%%ecx\n\t"
        ROOM_PUSH("$1") ROOM_PUSH("$0x1ca7c0") ROOM_PUSH("$0x5d974277") ROOM_PUSH("%%ecx")
        "call " NFS_ASM_CODE(5392672) "\n\t"
        "movl " NFS_ASM_AT(data_008F32B0, +0x0, 0x008f32b0) ",%%edx\n\t" ROOM_ADD("16")
        ROOM_PUSH("$255") ROOM_PUSH("$-1") ROOM_PUSH("%%edx")
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t" ROOM_PUSH("$0x53409360")
        "call " NFS_ASM_CODE(5336032) "\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : : "memory");
}

const char* __attribute__((noipa, optimize("no-omit-frame-pointer")))
CopyRoomName(RoomHostScreen* screen) {
    const char* package;
    asm volatile("movl " NFS_ASM_AT(bss_0091CA80, +0x0, 0x0091ca80) ",%%eax\n\taddl $42,%%eax\n\t"
        "pushl %%eax\n\tmovl %[self],%%edx\n\taddl $316,%%edx\n\tpushl %%edx\n\t"
        "call %P[copy]\n\tmovl %[self],%%edx\n\tmovl 16(%%edx),%%eax\n\taddl $8,%%esp"
        : "=a"(package) : [self] "m"(screen), [copy] "i"(&nfs::str::Copy)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return package;
}
const char* __attribute__((noipa, optimize("no-omit-frame-pointer")))
MarkAndNextPackage(RoomHostScreen* screen, void* node) {
    const char* package;
    asm volatile("pushl %[node]\n\tcall %P[mark]\n\t"
        "movl %[self],%%edx\n\tmovl 16(%%edx),%%eax\n\taddl $4,%%esp"
        : "=a"(package) : [self] "m"(screen), [node] "m"(node), [mark] "i"(&MarkSubtree)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return package;
}
unsigned char __attribute__((noipa, optimize("no-omit-frame-pointer")))
AskFormattedOption(RoomHostScreen* screen, char* name, unsigned index) {
    unsigned result;
    asm volatile("pushl %[index]\n\tpushl $" NFS_ASM_AT(rdata_0089EC98, +0x0, 0x0089ec98) "\n\t"
        "pushl $32\n\tpushl %[name]\n\tcall %P[format]\n\t"
        "movl %[self],%%edi\n\tmovl 16(%%edi),%%edi\n\t"
        "pushl %[name]\n\tcall %P[hash]\n\tpushl %%eax\n\tpushl %%edi\n\t"
        "call " NFS_ASM_CODE(5392464) "\n\tpushl %%eax\n\t"
        "call " NFS_ASM_CODE(5564560) "\n\taddl $32,%%esp"
        : "=a"(result)
        : [self] "m"(screen), [name] "m"(name), [index] "m"(index),
          [format] "i"(&nfs::str::FormatIgnoringSize), [hash] "i"(&nfs::str::HashUpperUnsigned)
        : "ecx", "edx", "edi", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(result);
}
}  // namespace

struct RoomHostScreen::Lifetime {
    RoomHostScreen* screen;
    void* setup;
    volatile int credit = -1;
    int cleanupStage = -1;
};
struct RoomHostScreen::Creation {
    const volatile unsigned* arguments;
    void* volatile allocation = nullptr;
    RoomHostScreen* volatile result = nullptr;
    volatile bool credit = false;
};

void RoomHostScreen::CleanupOne(void* payload) {
    auto& s = *static_cast<Lifetime*>(payload);
    switch (s.cleanupStage) {
    case 4:
        reinterpret_cast<TwoStageSlider*>(&s.screen->thirdPanel)->Destroy();
        break;
    case 3:
        reinterpret_cast<TwoStageSlider*>(&s.screen->secondPanel)->Destroy();
        break;
    case 2:
        reinterpret_cast<TwoStageSlider*>(&s.screen->firstPanel)->Destroy();
        break;
    case 1:
        Destroy_52c450(&s.screen->menu);
        break;
    case 0:
        reinterpret_cast<::nfs::frontend::BaseScreen*>(s.screen)->Destroy();
        break;
    }
}
void RoomHostScreen::ContinueCleanup(void* payload) {
    ReleaseLifetime(payload);
}
void RoomHostScreen::ReleaseLifetime(void* payload) {
    auto& s = *static_cast<Lifetime*>(payload);
    while (s.credit >= 0) {
        s.cleanupStage = s.credit;
        s.credit = s.cleanupStage - 1;
        platform::RunWithRuntimeCleanup(CleanupOne, ContinueCleanup, &s);
    }
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
RoomHostScreen::BeginMenu(Lifetime* lifetime) {
    static_assert(offsetof(Lifetime, credit) == 8);
    asm volatile("movl %[life],%%edi\n\tmovl (%%edi),%%esi\n\tmovl 16(%%esi),%%eax\n\t"
        "pushl $1\n\tpushl $0\n\tpushl $1\n\tpushl $1\n\tpushl $0\n\tpushl $0\n\tpushl %%eax\n\t"
        "leal 44(%%esi),%%ecx\n\tmovl $0,8(%%edi)\n\t"
        "movl $" NFS_ASM_AT(rdata_0089DF90, +0x0, 0x0089df90) "+4,(%%esi)\n\t"
        "call " NFS_ASM_CODE(5841264)
        : : [life] "m"(lifetime) : "esi", "edi", ROOM_CLOBBERS);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
RoomHostScreen::BeginSlider(Lifetime* lifetime) {
    asm volatile("movl %[life],%%edi\n\tmovl (%%edi),%%esi\n\tmovl 16(%%esi),%%eax\n\t"
        "pushl $0\n\tpushl $0\n\tpushl $1\n\tpushl $" NFS_ASM_AT(rdata_0089E8AC, +0x0, 0x0089e8ac) "\n\tpushl %%eax\n\t"
        "leal 224(%%esi),%%ecx\n\tmovl $1,8(%%edi)\n\t"
        "call " NFS_ASM_CODE(5722320)
        : : [life] "m"(lifetime) : "esi", "edi", ROOM_CLOBBERS);
}
void RoomHostScreen::ConstructStorage(void* payload) {
    auto& s = *static_cast<Lifetime*>(payload);
    auto* const screen = s.screen;
    ConstructBaseScreen_586290(screen, s.setup);
    BeginMenu(&s);
    BeginSlider(&s);
    screen->roomInvalid = 0;
    reinterpret_cast<SliderControl*>(&screen->firstPanel)->Initialize();
    screen->firstPanel.table = NFS_AT(rdata_0089B070, 0x28);
    s.credit = 2;
    reinterpret_cast<SliderControl*>(&screen->secondPanel)->Initialize();
    screen->secondPanel.table = NFS_AT(rdata_0089B070, 0x28);
    s.credit = 3;
    reinterpret_cast<SliderControl*>(&screen->thirdPanel)->Initialize();
    screen->thirdPanel.table = NFS_AT(rdata_0089B070, 0x28);
    s.credit = 4;
    net::PersonaRecordCache::BeginSessionChanges(nfs::sweep13::GetSingleton_79bac0());
    BuildRows(screen);
    const char* package = CopyRoomName(screen);
    constexpr unsigned keys[] = {0x444969fd, 0x444969fe, 0x3fbb7a4e, 0x688a1551};
    for (unsigned i = 0; i != 4; ++i) {
        void* const node = FindWidget(package, keys[i]);
        if (i != 3) {
            package = MarkAndNextPackage(screen, node);
        }
        else {
            MarkSubtree(node);
        }
    }
    s.credit = -1;
}
RoomHostScreen* RoomHostScreen::ConstructArguments(RoomHostScreen* screen,
                                                   const volatile unsigned* args) {
    Lifetime s{screen, reinterpret_cast<void*>(*args)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseLifetime, &s);
    return s.screen;
}
RoomHostScreen* NFS_THISCALL RoomHostScreen::Initialize(RoomHostScreen*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\t" ROOM_PUSH("%%eax") ROOM_PUSH("%%ecx")
        "call %P[body]\n\t" ROOM_ADD("8") "ret $4"
        : : [body] "i"(&ConstructArguments) : "memory");
}
void RoomHostScreen::DestroyStorage(void* payload) {
    auto& s = *static_cast<Lifetime*>(payload);
    auto* const screen = s.screen;
    Field<unsigned>(screen, 0) = NFS_AT(rdata_0089DF90, 4);
    const unsigned session = Global<unsigned>(NFS_AT(onlineManagerStorage));
    s.credit = 4;
    if (session) {
        ::nfs::net::PersonaRecordCache::FinishSessionChanges(nfs::sweep13::GetSingleton_79bac0());
    }
    QueueLobbyBeforePacket(0xd9656bec);
    nfs::sweep22::DropRing_586d40(&screen->menu);
    screen->thirdPanel.table = NFS_AT(rdata_0089B070);
    screen->secondPanel.table = NFS_AT(rdata_0089B070);
    screen->firstPanel.table = NFS_AT(rdata_0089B070);
    s.credit = 0;
    Destroy_52c450(&screen->menu);
    s.credit = -1;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(screen)->Destroy();
}
void NFS_THISCALL RoomHostScreen::Destroy(RoomHostScreen* screen) {
    Lifetime s{screen, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseLifetime, &s);
}
RoomHostScreen* RoomHostScreen::DeleteArguments(RoomHostScreen* screen,
                                                const volatile unsigned char* flags) {
    RoomHostScreen* volatile held = screen;
    Destroy(held);
    if (*flags & 1) {
        CodeAt<void*(void*)>(0x652b00)(held);
    }
    return held;
}
RoomHostScreen* NFS_THISCALL RoomHostScreen::Delete(RoomHostScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\t" ROOM_PUSH("%%eax") ROOM_PUSH("%%ecx")
        "call %P[body]\n\t" ROOM_ADD("8") "ret $4"
        : : [body] "i"(&DeleteArguments) : "memory");
}
void RoomHostScreen::CreateStorage(void* payload) {
    auto& s = *static_cast<Creation*>(payload);
    s.allocation = ::nfs::memory::runtime::Allocate(0x21c);
    s.credit = true;
    if (s.allocation) {
        s.result = Initialize(static_cast<RoomHostScreen*>(s.allocation),
                              reinterpret_cast<void*>(*s.arguments));
    }
    s.credit = false;
}
void RoomHostScreen::ReleaseCreation(void* payload) {
    auto& s = *static_cast<Creation*>(payload);
    if (s.credit) {
        s.credit = false;
        ::nfs::memory::runtime::Release(s.allocation);
    }
}
RoomHostScreen* RoomHostScreen::CreateArguments(const volatile unsigned* args) {
    Creation s{args};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &s);
    return s.result;
}
RoomHostScreen* RoomHostScreen::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\t" ROOM_PUSH("%%eax")
        "call %P[body]\n\t" ROOM_ADD("4") "ret"
        : : [body] "i"(&CreateArguments) : "memory");
}

void RoomHostScreen::Route(RoomHostScreen* screen, const volatile unsigned* args) {
    if (!screen->roomInvalid) {
        const char* const room = reinterpret_cast<const char*>(
            static_cast<unsigned char*>(Global<void*>(NFS_AT(bss_0091CA80))) + 0x2a);
        if (nfs::str::Compare(screen->roomName, room) != 0) {
            QueueRoom(screen, 0x911ab364, -4);
            screen->roomInvalid = 1;
        }
    }
    // Native loads the actual incoming message only after the callbacks above.
    const unsigned message = *args;
    switch (message) {
    case 0x72619778:
        if (!screen->roomInvalid) {
            DispatchEdgeCode_5a8cb0(&screen->menu);
            CodeAt<PlainFn>(0x5110d0)(&screen->menu);
        }
        return;
    case 0x0c407210:
    case 0x406415e3: {
        if (screen->roomInvalid) {
            return;
        }
        RoomHostRow* const entry = screen->menu.selectedEntry;
        if (entry) {
            QueueSelection(entry);
        }
        ::nfs::frontend::ScreenPackageStack::Pop(Global<void*>(NFS_AT(publishedFrontendController)), 1);
        SelectAndQueueLobby();
        return;
    }
    case 0x911ab364: {
        ::nfs::frontend::ScreenPackageStack::Pop(Global<void*>(NFS_AT(publishedFrontendController)), 1);
        void* const node = FindWidget(Global<const char*>(NFS_AT(data_008F32B0)), 0x5d974277);
        if (node) {
            auto* const widget = static_cast<FEObject*>(node);
            void* const script = widget->FindScript(reinterpret_cast<const void*>(0x1ca7c0));
            if (script) {
                widget->MakeScriptCurrent(script, 0);
                Field<unsigned>(script, 0x10) = 0;
            }
        }
        QueueWithLateEngine(Global<const char*>(NFS_AT(data_008F32B0)), 0x53409360);
        return;
    }
    case 0x9803f6e2: {
        char name[32]{};
        StepListPointer_5a5540(&screen->menu);
        const unsigned index = CodeAt<unsigned NFS_THISCALL(void*, unsigned)>(0x586ca0)(
            &screen->menu, Field<unsigned>(&screen->menu, 0x24));
        if (AskFormattedOption(screen, name, index)) {
            QueueWithLateEngine(Package(screen), 0x0c407210);
        }
        return;
    }
    case 0x911c0a4b:
        if (!screen->roomInvalid) {
            ScrollNext_5a8c50(&screen->menu);
            RoomHostRow* const row = screen->menu.currentRow;
            if (row) {
                CodeAt<void NFS_THISCALL(void*, unsigned)>(0x586760)(row, 0x249db7b7);
            }
        }
        return;
    default:
        return;
    }
}
void NFS_THISCALL RoomHostScreen::Notify(RoomHostScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\t" ROOM_PUSH("%%eax") ROOM_PUSH("%%ecx")
        "call %P[body]\n\t" ROOM_ADD("8") "ret $16"
        : : [body] "i"(&Route) : "memory");
}

NFS_BIND_CODE(0x0054b040, RoomHostScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x0054b040, RoomHostScreen::Initialize);
NFS_BIND_CODE(0x0053aa80, RoomHostScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0053aa80, RoomHostScreen::Destroy);
NFS_BIND_CODE(0x0054b210, RoomHostScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0054b210, RoomHostScreen::Delete);
NFS_BIND_CODE(0x00556250, RoomHostScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00556250, RoomHostScreen::Create);
NFS_BIND_CODE(0x005562b0, RoomHostScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x005562b0, RoomHostScreen::Notify);

}  // namespace nfs::frontend
