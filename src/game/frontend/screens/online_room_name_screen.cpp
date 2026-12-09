#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/online_room_name_screen.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_593920(void*, void*);
void NFS_THISCALL UIWidgetMenu_NotificationMessage(void*, unsigned, void*, unsigned, unsigned);
void NFS_THISCALL VisitEntries_588d20(void*);
bool NFS_THISCALL Handle_5131f0(void*, void*);
}
namespace nfs::str { char* CopyN(char*, const char*, unsigned); }
namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
#define ROOM_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define ROOM_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define ROOM_SAVE_ESI ROOM_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define ROOM_POP_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
#define ROOM_SAVE_EDI ROOM_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
#define ROOM_POP_EDI "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
}
struct OnlineRoomNameScreen::Construction {
    OnlineRoomNameScreen* volatile screen;
    volatile unsigned* argumentCell;
    void* setup;
    void* volatile allocation = nullptr;
    volatile unsigned baseCredit = 0;
    volatile unsigned fieldCredit = 0;
};
struct OnlineRoomNameScreen::Creation {
    const volatile unsigned* argumentCell;
    void* volatile allocation = nullptr;
    OnlineRoomNameScreen* volatile result = nullptr;
    volatile bool credit = false;
};
struct OnlineRoomNameScreen::TailDispatch { void* engine; unsigned pending; };

void OnlineRoomNameScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.fieldCredit) {
        state.fieldCredit = 0;
        platform::RunWithRuntimeCleanup([](void* p) {
            auto& state = *static_cast<Construction*>(p);
            // Native state 1 borrows the overwritten constructor argument.
            ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.argumentCell));
        }, [](void* p) {
            auto& state = *static_cast<Construction*>(p);
            if (state.baseCredit) { state.baseCredit = 0; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
        }, &state);
    }
    if (state.baseCredit) { state.baseCredit = 0; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
}
void OnlineRoomNameScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    Construct_593920(screen, state.setup);
    AllocateField(&state);
    void* const raw = state.allocation;
    if (raw != nullptr) {
        CodeAt<void* NFS_THISCALL(void*, unsigned, void*, unsigned, unsigned)>(0x00589600u)(
            raw, 12, reinterpret_cast<void*>(NFS_AT(sharedZeroSentinel)), 5, 1);
        Field<unsigned>(raw, 0) = NFS_AT(rdata_0089CA38);
    }
    void* const attached = AttachField(&state, raw);
    void* const item = PublishAndPick(screen, attached);
    LabelField(screen, item);
    CodeAt<void NFS_THISCALL(void*, void*)>(0x005a5ea0u)(screen, screen->fieldHandle);
    state.baseCredit = 0;
}
OnlineRoomNameScreen* OnlineRoomNameScreen::ConstructArguments(OnlineRoomNameScreen* screen, volatile unsigned* arguments) {
    Construction state{screen, arguments, reinterpret_cast<void*>(*arguments)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return state.screen;
}
OnlineRoomNameScreen* NFS_THISCALL OnlineRoomNameScreen::Initialize(OnlineRoomNameScreen*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ROOM_PUSH("%%eax") ROOM_PUSH("%%ecx")
        "call %P[body]\n\t" ROOM_ADD("8") "ret $4" : : [body] "i"(&ConstructArguments) : "memory");
}
void OnlineRoomNameScreen::AllocateField(Construction*) {
    static_assert(offsetof(Construction, allocation) == 12 && offsetof(Construction, baseCredit) == 16 &&
                  offsetof(Construction, fieldCredit) == 20);
    asm volatile(ROOM_SAVE_ESI ROOM_SAVE_EDI
        "movl 12(%%esp), %%esi\n\tmovl (%%esi), %%edi\n\t" ROOM_PUSH("$0x18c")
        "movl $1, 16(%%esi)\n\tmovl $" NFS_ASM_AT(rdata_0089DD1C, +0x0, 0x0089dd1c) ", (%%edi)\n\tmovb $0, 300(%%edi)\n\t"
        "call " NFS_ASM_CODE(6630096) "\n\t" ROOM_ADD("4")
        "movl %%eax, 12(%%esi)\n\tmovl 4(%%esi), %%edx\n\tmovl %%eax, (%%edx)\n\tmovl $1, 20(%%esi)\n\t"
        ROOM_POP_EDI ROOM_POP_ESI "ret" : : : "memory");
}
void* OnlineRoomNameScreen::AttachField(Construction*, void*) {
    asm volatile("movl 4(%%esp), %%edx\n\tmovl (%%edx), %%ecx\n\t"
        ROOM_PUSH("8(%%esp)") "movl $0, 20(%%edx)\n\tcall " NFS_ASM_CODE(5802480) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
void* OnlineRoomNameScreen::PublishAndPick(OnlineRoomNameScreen*, void*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%eax\n\t"
        ROOM_PUSH("%%eax") "movl %%eax, 292(%%ecx)\n\tcall " NFS_ASM_CODE(5800576) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
void OnlineRoomNameScreen::LabelField(OnlineRoomNameScreen*, void*) {
    asm volatile(ROOM_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 12(%%esp), %%edx\n\t" ROOM_PUSH("$0x332c0b6f")
        "movl %%edx, 296(%%esi)\n\t"
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\tmovl 296(%%esi), %%ecx\n\t" ROOM_ADD("4")
        ROOM_PUSH("%%eax") "call " NFS_ASM_CODE(5721648) "\n\t.cfi_adjust_cfa_offset -4\n\t"
        ROOM_POP_ESI "ret" : : : "memory");
}
void NFS_THISCALL OnlineRoomNameScreen::Destroy(OnlineRoomNameScreen* screen) {
    static_cast<volatile OnlineRoomNameScreen*>(screen)->base.table = NFS_AT(rdata_0089DD1C);
    reinterpret_cast<UIWidgetMenu*>(screen)->Destroy();
}
OnlineRoomNameScreen* OnlineRoomNameScreen::DeleteArguments(OnlineRoomNameScreen* screen, const volatile unsigned char* flags) {
    OnlineRoomNameScreen* volatile held = screen;
    Destroy(held);
    if ((*flags & 1u) != 0) CodeAt<void*(void*)>(0x00652b00u)(held);
    return held;
}
OnlineRoomNameScreen* NFS_THISCALL OnlineRoomNameScreen::Delete(OnlineRoomNameScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ROOM_PUSH("%%eax") ROOM_PUSH("%%ecx")
        "call %P[body]\n\t" ROOM_ADD("8") "ret $4" : : [body] "i"(&DeleteArguments) : "memory");
}
void OnlineRoomNameScreen::CaptureName(OnlineRoomNameScreen* screen) {
    void* const entry = screen->selectedEntry;
    if (entry == screen->fieldItem) {
        nfs::str::CopyN(screen->roomName, static_cast<const char*>(entry) + 0x4c, 13);
    }
    VisitEntries_588d20(screen);
}
bool OnlineRoomNameScreen::AcceptName(OnlineRoomNameScreen* screen, void* payload) {
    if (Field<unsigned>(payload, 0x10) != 0xd79b07a0u) return false;
    char* const heldName = screen->roomName;
    if (!Handle_5131f0(screen, heldName)) return false;
    CodeAt<void NFS_THISCALL(void*, const char*)>(0x0050e140u)(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134, heldName);
    auto* const registry = static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00));
    // Hold the engine before publication, as the incoming global can alias it.
    void* const engine = NFS_OBJ(publishedFrontendController);
    PublishNameAndPop(registry + 0x145, engine);
    return true;
}
void OnlineRoomNameScreen::PublishNameAndPop(void*, void*) {
    asm volatile("movl 4(%%esp), %%edx\n\tmovl 8(%%esp), %%ecx\n\t" ROOM_PUSH("$1")
        "movl %%edx, " NFS_ASM_AT(bss_0091CA74, +0x0, 0x0091ca74) "\n\tcall %P[pop]\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [pop] "i"(&::nfs::frontend::screen_stack_entries::Pop) : "memory");
}
void OnlineRoomNameScreen::QueueResult(volatile unsigned* arguments, TailDispatch* tail, unsigned result) {
    // Native tail dispatch overwrites the four physical incoming words first.
    arguments[3] = 0xff;
    arguments[2] = 0xffffffffu;
    arguments[1] = NFS_AT(rdata_0089AE0C);
    arguments[0] = result;
    tail->engine = NFS_OBJ(publishedFrontendController);
    tail->pending = 1;
}
void OnlineRoomNameScreen::RouteMessage(OnlineRoomNameScreen* screen, volatile unsigned* arguments, TailDispatch* tail) {
    struct HeldNotification { volatile unsigned message, payload, third, fourth; } held{
        arguments[0], arguments[1], arguments[2], arguments[3]};
    tail->pending = 0;
    UIWidgetMenu_NotificationMessage(screen, held.message, reinterpret_cast<void*>(held.payload), held.third, held.fourth);
    switch (held.message) {
    case 0xda5b8712u: CaptureName(screen); return;
    case 0xc9d30688u: VisitEntries_588d20(screen); return;
    case 0x0c407210u:
        if (AcceptName(screen, reinterpret_cast<void*>(held.payload))) QueueResult(arguments, tail, 0x08905384u);
        return;
    case 0x911ab364u:
        ::nfs::frontend::ScreenPackageStack::Pop(NFS_OBJ(publishedFrontendController), 1);
        QueueResult(arguments, tail, 0xf7f19667u);
        return;
    default: return;
    }
}
void NFS_THISCALL OnlineRoomNameScreen::Notify(OnlineRoomNameScreen*, unsigned, void*, unsigned, unsigned) {
    asm volatile("subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\tleal 12(%%esp), %%eax\n\tleal (%%esp), %%edx\n\t"
        ROOM_PUSH("%%edx") ROOM_PUSH("%%eax") ROOM_PUSH("%%ecx") "call %P[body]\n\t" ROOM_ADD("12")
        "movl (%%esp), %%ecx\n\tmovl 4(%%esp), %%eax\n\t" ROOM_ADD("8")
        "testl %%eax, %%eax\n\tjnz 1f\n\tret $16\n\t1: jmp " NFS_ASM_CODE(5336032)
        : : [body] "i"(&RouteMessage) : "memory");
}
void OnlineRoomNameScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(0x13c);
    state.credit = true;
    if (state.allocation != nullptr) {
        void* const setup = reinterpret_cast<void*>(*state.argumentCell);
        state.result = Initialize(static_cast<OnlineRoomNameScreen*>(state.allocation), setup);
    }
    state.credit = false;
}
void OnlineRoomNameScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.credit) {
        state.credit = false;
        ::nfs::memory::runtime::Release(state.allocation);
    }
}
OnlineRoomNameScreen* OnlineRoomNameScreen::CreateArguments(const volatile unsigned* argumentCell) {
    Creation state{argumentCell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
OnlineRoomNameScreen* OnlineRoomNameScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ROOM_PUSH("%%eax") "call %P[body]\n\t" ROOM_ADD("4") "ret"
        : : [body] "i"(&CreateArguments) : "memory");
}
NFS_BIND_CODE(0x00537640, OnlineRoomNameScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x00537640, OnlineRoomNameScreen::Initialize);
NFS_BIND_CODE(0x00537720, OnlineRoomNameScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x00537720, OnlineRoomNameScreen::Delete);
NFS_BIND_CODE(0x00537740, OnlineRoomNameScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00537740, OnlineRoomNameScreen::Destroy);
NFS_BIND_CODE(0x00537750, OnlineRoomNameScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x00537750, OnlineRoomNameScreen::Notify);
NFS_BIND_CODE(0x0054ac80, OnlineRoomNameScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0054ac80, OnlineRoomNameScreen::Create);
}  // namespace nfs::frontend
