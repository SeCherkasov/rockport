#include "core/original_data/shared/text_tokens.h"
#include "game/init/original_data/track_transition_slot.h"
#include "game/runtime/flow/manager.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/loading/package_names.h"
#include "game/message/events/nis_visual_state.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_manager_asm.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/attrib/database/database.h"
#include "game/string/string.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/sim/world.h"
#include "game/init/region_unload_transition.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/effect.h"
#include "game/race/database/race_database.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/legacy/eworldmapon.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "platform/native_frame_unwind.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
unsigned char AskPhotoAllowed_542670(int slot, unsigned char allow, unsigned char forced);
unsigned BitOfIndex_573020(unsigned index);
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
unsigned* MNotifyMusicFlow__GetKind(unsigned* out);
unsigned* MSetCopAutoSpawnMode__GetKind(unsigned* out);
}  // namespace nfs::message
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



namespace nfs::message {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005DD930, thiscall on the registry held at 0x0091E00C, ret 0x4: the
// object for a handle, or null.
using Lookup621090Fn = void* NFS_THISCALL(void* registry, unsigned handle);
// 0x005FA3C0, thiscall, ret 0x4.
using Link621090Fn = void NFS_THISCALL(void* self, void* other);
constexpr unsigned kVtable621090 = ::nfs::copy::at::rdata_008A6930 + 0x10;
constexpr unsigned kBaseVtable621090 = ::nfs::copy::at::rdata_008A66F8;

// 0x005D0DF0, thiscall, ret 0x4: visits one field with the argument.
using Visit621160Fn = void NFS_THISCALL(void* field, void* argument);

// cFEng at 0x0091CADC. 0x00516B50 IsPackagePushed: thiscall, ret 0x4,
// answers in AL.
// 0x00516E10 FEManager::Get: cdecl, no arguments.
using IsPushed621cc0Fn = bool NFS_THISCALL(void* engine, const char* name);
using Push621cc0Fn = void NFS_THISCALL(void* engine, const char* name,
                                       int mode);
using Manager621cc0Fn = void*();
constexpr auto kEngine621cc0 = NFS_DATA_LOCATION(publishedFrontendController);
constexpr unsigned kPackage621cc0 = ::nfs::copy::at::rdata_0089E3A8;

// 0x00454640 Attrib::StringToKey and 0x005CC240 stringhash32: cdecl, one
// stack word each.
using StringKey622860Fn = unsigned(const char* text);
// 0x0065FAF0 Hermes::Message::Deliver, thiscall, bare ret.
using Deliver622860Fn = void NFS_THISCALL(void* message);

// 0x00447390, cdecl, four stack words.
using Doors622b60Fn = void(int index, unsigned first, unsigned second,
                           unsigned third);

// 0x006F3560 NIS_NukeSmackablesWithinRange: cdecl, two stack words, the
// point and the radius (passed here as the word it is stored as).
using Nuke622fd0Fn = void(const float* point, unsigned radiusBits);

// 0x00460C50 bStrLen and 0x005AF1C0 FEHashUpper: cdecl, one stack word.
using Hash623060Fn = unsigned(const char* text);

// 0x006F4430 Sim::Effect::Fire: cdecl, seven stack words.
using Fire6232c0Fn = void(void* collection, const float* position,
                          const float* direction, void* owner,
                          void* subject, void* context, void* found);

// 0x005257F0 cFEng::QueuePackagePush: thiscall, ret 0x10.
using PushPackage624360Fn = void NFS_THISCALL(void* engine,
                                              const char* name, int value,
                                              int joy, int extra);

// 0x006022D0 GRaceDatabase::GetRaceFromActivity: thiscall, ret 0x4.
using RaceOf6245a0Fn = void* NFS_THISCALL(void* database, void* activity);
// 0x005FAB40 GRaceParameters::GetEventHash: thiscall, bare ret.
constexpr auto kGameState6245a0 = NFS_DATA_LOCATION(publishedGameFlow, 0x20);

// 0x00569CC0 DismissChyron: cdecl, no arguments.
using Dismiss624620Fn = void();
// 0x006672D0: bare ret; given 0x00925E70 in ecx, which it does not read.

// 0x00516B90 cFEng::IsPackageInControl: thiscall, ret 0x4, answers in al.
using InControl624f50Fn = bool NFS_THISCALL(void* engine, const char* name);
// 0x005258B0 cFEng::QueuePackagePop: thiscall, ret 0x4.
using QueuePop624f50Fn = void NFS_THISCALL(void* engine, int count);

// Message _GetKind accessors (0x004056D0, 0x004AE2C0): cdecl, one word;
// write the kind hash through it and answer the pointer.
using GetKind624d30Fn = unsigned*(unsigned* out);


// 0x00525940 cFEng::QueuePackageSwitch: thiscall, ret 0x10.
using Switch625ad0Fn = void NFS_THISCALL(void* engine, const char* name,
                                         int value, int joy, int extra);


}  // namespace

// 0x00621090: retain its original THIS0 FS/state/action frame and per-use order.
void NFS_THISCALL Destroy_621090([[maybe_unused]] void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8875048) "\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0],esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "push edi\n\t"
        "mov DWORD PTR [esp+8],esi\n\t"
        "mov DWORD PTR [esi],offset " NFS_ASM_AT(rdata_008A6930, +0x10, 0x008a6940) "\n\t"
        "mov eax,DWORD PTR [esi+8]\n\t"
        "mov ecx,DWORD PTR ds:[%c[manager]]\n\t"
        "push eax\n\t"
        "mov DWORD PTR [esp+0x18],0\n\t"
        "call " NFS_ASM_CODE(6150448) "\n\t"
        "mov ecx,DWORD PTR [esi+0xc]\n\t"
        "push ecx\n\t"
        "mov ecx,DWORD PTR ds:[%c[manager]]\n\t"
        "mov edi,eax\n\t"
        "call " NFS_ASM_CODE(6150448) "\n\t"
        "test edi,edi\n\t"
        "je .Ldestroy621090_end_%=\n\t"
        "test eax,eax\n\t"
        "je .Ldestroy621090_end_%=\n\t"
        "push eax\n\t"
        "mov ecx,edi\n\t"
        "call " NFS_ASM_CODE(6267840) "\n\t"
        ".Ldestroy621090_end_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "mov DWORD PTR [esi],offset " NFS_ASM_AT(rdata_008A66F8, +0x0, 0x008a66f8) "\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0],ecx\n\t"
        "add esp,0x10\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875040)
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "jmp " NFS_ASM_CODE(6422256) "\n\t"
        NFS_ASM_ENTRY(8875048)
        "mov eax,offset " NFS_ASM_AT(rdata_008D9A04, +0x0, 0x008d9a04) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        : [manager] "i"(&::nfs::attrib::detail::currentGameplayManager)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00621160: cdecl two raw words; retain its native FS/state frame and
// original computed-field null gates, cached arguments and true E+4 write.
void Visit_621160([[maybe_unused]] void* self, [[maybe_unused]] void* argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8875112) "\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0],esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi,DWORD PTR [esp+0x18]\n\t"
        "lea ecx,[esi+4]\n\t"
        "push edi\n\t"
        "mov DWORD PTR [esp+0x1c],esi\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov edi,DWORD PTR [esp+0x20]\n\t"
        "mov DWORD PTR [esp+0x14],0\n\t"
        "je .Lvisit621160_next0_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit621160_next0_%=:\n\t"
        "lea ecx,[esi+8]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],1\n\t"
        "je .Lvisit621160_next1_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit621160_next1_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0],ecx\n\t"
        "add esp,0x10\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875072)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,4\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875092)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,8\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875112)
        "mov eax,offset " NFS_ASM_AT(rdata_008D9A30, +0x0, 0x008d9a30) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00621CC0: retain its native THIS0 FS/state/action frame, conditional
// FE calls and per-use global reads; the normal full EAX reply is self.
void* NFS_THISCALL Construct_621cc0([[maybe_unused]] void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8875624) "\n\t"
        "mov eax, DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0], esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi, ecx\n\t"
        "mov DWORD PTR [esp + 4], esi\n\t"
        "mov DWORD PTR [esi + 4], 0x10\n\t"
        "mov DWORD PTR [esi],offset " NFS_ASM_AT(rdata_008A6B98, +0x18, 0x008a6bb0) "\n\t"
        "mov ecx,DWORD PTR ds:[" NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) "]\n\t"
        "push offset " NFS_ASM_AT(rdata_0089E3A8, +0x0, 0x0089e3a8) "\n\t"
        "mov DWORD PTR [esp + 0x14], 0\n\t"
        "call " NFS_ASM_CODE(5335888) "\n\t"
        "test al, al\n\t"
        "je .Lconstruct621cc0_621d16_%=\n\t"
        "mov ecx,DWORD PTR ds:[" NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) "]\n\t"
        "push offset " NFS_ASM_AT(rdata_0089E3A8, +0x0, 0x0089e3a8) "\n\t"
        "call nfs_screen_stack_pop_uncontrolled\n\t"
        ".Lconstruct621cc0_621d16_%=:\n\t"
        "mov ecx, DWORD PTR [esp + 8]\n\t"
        "mov eax, esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0], ecx\n\t"
        "add esp, 0x10\n\t"
        "ret \n\t"
        NFS_ASM_ENTRY(8875616)
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "jmp " NFS_ASM_CODE(6422256) "\n\t"
        NFS_ASM_ENTRY(8875624)
        "mov eax,offset " NFS_ASM_AT(rdata_008D9C70, +0x0, 0x008d9c70) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00621D60: retain its native THIS0 FS/state/action frame, conditional
// FE calls and per-use global reads; the normal full EAX reply is self.
void* NFS_THISCALL Construct_621d60([[maybe_unused]] void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8875656) "\n\t"
        "mov eax, DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0], esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi, ecx\n\t"
        "mov DWORD PTR [esp + 4], esi\n\t"
        "mov DWORD PTR [esi + 4], 0x10\n\t"
        "mov DWORD PTR [esi],offset " NFS_ASM_AT(rdata_008A6BB8, +0x1c, 0x008a6bd4) "\n\t"
        "mov ecx,DWORD PTR ds:[" NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) "]\n\t"
        "push offset " NFS_ASM_AT(rdata_0089E3A8, +0x0, 0x0089e3a8) "\n\t"
        "mov DWORD PTR [esp + 0x14], 0\n\t"
        "call " NFS_ASM_CODE(5335888) "\n\t"
        "test al, al\n\t"
        "jne .Lconstruct621d60_621dc0_%=\n\t"
        "call " NFS_ASM_CODE(5336592) "\n\t"
        "push 0x67\n\t"
        "mov BYTE PTR [eax], 1\n\t"
        "mov ecx,DWORD PTR ds:[" NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) "]\n\t"
        "push offset " NFS_ASM_AT(rdata_0089E3A8, +0x0, 0x0089e3a8) "\n\t"
        "call nfs_screen_stack_push_uncontrolled\n\t"
        ".Lconstruct621d60_621dc0_%=:\n\t"
        "mov ecx, DWORD PTR [esp + 8]\n\t"
        "mov eax, esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0], ecx\n\t"
        "add esp, 0x10\n\t"
        "ret \n\t"
        NFS_ASM_ENTRY(8875648)
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "jmp " NFS_ASM_CODE(6422256) "\n\t"
        NFS_ASM_ENTRY(8875656)
        "mov eax,offset " NFS_ASM_AT(rdata_008D9C94, +0x0, 0x008d9c94) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}


// 0x00622B60, 129 bytes. Event constructor: size word +0x04 = 0x20,
// vtable 0x008A6EF8, the four arguments into +0x08..+0x14, and for an
// index 0..3 (`jl`/`jge` at 0x00622BB0/0x00622BB5) hands them on to
// 0x00447390. The SEH frame is not reproduced. thiscall, ret 0x10;
// answers self.
void* NFS_THISCALL Construct_622b60(void* self, int index, unsigned first,
                                    unsigned second, unsigned third) {
    At<unsigned>(self, 0x4) = 0x20;
    At<unsigned>(self, 0xc) = first;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6EE8, __builtin_offsetof(::nfs::copy::Rdata_008A6EE8, field_10));
    At<int>(self, 0x8) = index;
    At<unsigned>(self, 0x10) = second;
    At<unsigned>(self, 0x14) = third;
    if (index >= 0 && index < 4) {
        ::nfs::CodeAt<Doors622b60Fn>(0x00447390u)(index, first, second,
                                                  third);
    }
    return self;
}

// 0x00622D20, 108 bytes. Destructor: with vtable 0x008A6F3C in place,
// copies the index +0x08 into the word at 0x00902144 when it is 0..3 and
// writes -1 otherwise (the table at 0x00622D8C maps -1 and anything past
// 3 to the same case), then puts the base vtable 0x008A66F8 back.
// thiscall with no stack words, bare ret.
void NFS_THISCALL Destroy_622d20(void* self) {
    const int index = At<int>(self, 0x8);
    At<unsigned>(self, 0) = NFS_AT(rdata_008A6F30, __builtin_offsetof(::nfs::copy::Rdata_008A6F30, field_0C));
    Global<int>(NisDoorSelectionAddress()) =
        static_cast<unsigned>(index) < 4 ? index : -1;
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00622FD0: retain its original THIS0 FS/state/action frame and per-use order.
void NFS_THISCALL Destroy_622fd0([[maybe_unused]] void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8876104) "\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0],esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "mov DWORD PTR [esp+4],esi\n\t"
        "mov DWORD PTR [esi],offset " NFS_ASM_AT(rdata_008A6FB8, +0xc, 0x008a6fc4) "\n\t"
        "fld DWORD PTR [esi+0xc]\n\t"
        "mov eax,DWORD PTR [esi+0x10]\n\t"
        "fchs\n\t"
        "mov edx,DWORD PTR [esi+0x14]\n\t"
        "fstp DWORD PTR [esp+8]\n\t"
        "mov ecx,DWORD PTR [esi+8]\n\t"
        "mov DWORD PTR [esp+0xc],eax\n\t"
        "push edx\n\t"
        "lea eax,[esp+0xc]\n\t"
        "push eax\n\t"
        "mov DWORD PTR [esp+0x24],0\n\t"
        "mov DWORD PTR [esp+0x18],ecx\n\t"
        "call " NFS_ASM_CODE(7288160) "\n\t"
        "mov ecx,DWORD PTR [esp+0x1c]\n\t"
        "add esp,8\n\t"
        "mov DWORD PTR [esi],offset " NFS_ASM_AT(rdata_008A66F8, +0x0, 0x008a66f8) "\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0],ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876096)
        "mov ecx,DWORD PTR [ebp-0x1c]\n\t"
        "jmp " NFS_ASM_CODE(6422256) "\n\t"
        NFS_ASM_ENTRY(8876104)
        "mov eax,offset " NFS_ASM_AT(rdata_008D9E5C, +0x0, 0x008d9e5c) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00623060, 179 bytes. Event constructor: size word +0x04 = 0x10,
// vtable 0x008A6FDC, package name +0x08 and message text +0x0C; when both
// are set and non-empty and the cFEng at 0x0091CADC exists, queues the
// upper-case hash of the message to the package. The SEH frame is not
// reproduced. thiscall, ret 0x8; answers self.
void* NFS_THISCALL Construct_623060(void* self, const char* package,
                                    const char* message) {
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6FCC, __builtin_offsetof(::nfs::copy::Rdata_008A6FCC, field_10));
    At<const char*>(self, 0x8) = package;
    At<const char*>(self, 0xc) = message;
    if (package == nullptr || message == nullptr) {
        return self;
    }
    if (static_cast<int>(::nfs::str::Length(package)) == 0) {
        return self;
    }
    if (static_cast<int>(::nfs::str::Length(
            At<const char*>(self, 0xc))) == 0) {
        return self;
    }
    void* engine = Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0));
    if (engine != nullptr) {
        const char* name = At<const char*>(self, 0x8);
        const unsigned hash = ::nfs::Named<Hash623060Fn>(&::nfs::str::HashUpperUnsigned)(
            At<const char*>(self, 0xc));
        ::nfs::frontend::ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(engine), hash, name, 0);
    }
    return self;
}

// 0x00623140: cdecl two raw words; retain its native FS/state frame and
// original computed-field null gates, cached arguments and true E+4 write.
void Visit_623140([[maybe_unused]] void* self, [[maybe_unused]] void* argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8876200) "\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0],esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi,DWORD PTR [esp+0x18]\n\t"
        "lea ecx,[esi+4]\n\t"
        "push edi\n\t"
        "mov DWORD PTR [esp+0x1c],esi\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov edi,DWORD PTR [esp+0x20]\n\t"
        "mov DWORD PTR [esp+0x14],0\n\t"
        "je .Lvisit623140_next0_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit623140_next0_%=:\n\t"
        "lea ecx,[esi+8]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],1\n\t"
        "je .Lvisit623140_next1_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit623140_next1_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0],ecx\n\t"
        "add esp,0x10\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876160)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,4\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876180)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,8\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876200)
        "mov eax,offset " NFS_ASM_AT(rdata_008D9EAC, +0x0, 0x008d9eac) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x006232C0, 171 bytes. Destructor that fires an effect: with vtable
// 0x008A7010 in place, looks up the collection named +0x08 in class
// 0xEBCEE74C and, when found, fires it at the point (-[+0x10], [+0x14],
// [+0x0C]) with the direction (-[+0x1C], [+0x20], [+0x18]); both
// negations are rounded by `fstp` (0x00623319, 0x0062332B). Then the base
// vtable 0x008A66F8 goes back. The SEH frame is not reproduced.
// thiscall with no stack words, bare ret.
void NFS_THISCALL Destroy_6232c0(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A7000, __builtin_offsetof(::nfs::copy::Rdata_008A7000, field_10));
    const char* name = At<const char*>(self, 0x8);
    if (name != nullptr) {
        const unsigned key =
            ::nfs::Named<StringKey622860Fn>(&::nfs::HashString)(name);
        auto* const collection = ::nfs::attrib::Database::FindCollection(0xebcee74cu, key);
        if (collection != nullptr) {
            float direction[3];
            float position[3];
            volatile float negated = -At<float>(self, 0x1c);
            direction[0] = negated;
            ::nfs::StoreWord(direction, 4, At<unsigned>(self, 0x20));
            ::nfs::StoreWord(direction, 8, At<unsigned>(self, 0x18));
            negated = -At<float>(self, 0x10);
            position[0] = negated;
            ::nfs::StoreWord(position, 4, At<unsigned>(self, 0x14));
            ::nfs::StoreWord(position, 8, At<unsigned>(self, 0xc));
            ::nfs::sim::SimEffect::Fire(
                collection, position, direction, nullptr, nullptr, nullptr,
                nullptr);
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x006245A0, 127 bytes. Event constructor: size word +0x04 = 0x10,
// vtable 0x008A72C8, the activity +0x08. In game state 6 with an
// activity, looks its race up in the race database at 0x0091E004 and,
// when found, stores the race's event hash at +0x2D4 of the object held
// at 0x0091E00C. The SEH frame is not reproduced. thiscall, ret 0x4;
// answers self.
void* NFS_THISCALL Construct_6245a0(void* self, void* activity) {
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A72B4, __builtin_offsetof(::nfs::copy::Rdata_008A72B4, field_14));
    At<void*>(self, 0x8) = activity;
    if (Global<int>(NFS_LOCATION_ADDRESS(kGameState6245a0)) == 6 && activity != nullptr) {
        void* race = reinterpret_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindForActivity(reinterpret_cast<const ::nfs::race::GameplayActivity*>(activity));
        if (race != nullptr) {
            void* holder = ::nfs::attrib::GameplayManager::Current();
            At<unsigned>(holder, 0x2d4) =
                static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->EventHash());
        }
    }
    return self;
}

// 0x00624620, 125 bytes. Destructor: with vtable 0x008A72C8 in place, in
// game state 6 dismisses the chyron, pops FadeScreen.fng (0x00897404)
// when it is pushed and runs 0x006672D0; then the base vtable 0x008A66F8
// goes back. The SEH frame is not reproduced. thiscall with no stack
// words, bare ret.
void NFS_THISCALL Destroy_624620(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A72B4, __builtin_offsetof(::nfs::copy::Rdata_008A72B4, field_14));
    if (Global<int>(NFS_LOCATION_ADDRESS(kGameState6245a0)) == 6) {
        ::nfs::CodeAt<Dismiss624620Fn>(0x00569cc0u)();
        const char* name = reinterpret_cast<const char*>(NFS_AT(rdata_00897404));
        if (::nfs::Named<IsPushed621cc0Fn>(&::nfs::frontend::NameExists_516b50)(
                Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)), name)) {
            frontend::ScreenPackageStack::Current()->PopUncontrolledPackage(name);
        }
        ::nfs::init::RegionUnloadTransition::ToRegion(
            reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00624F50, 166 bytes. Event constructor: size word +0x04 = 0x10,
// vtable 0x008A74AC, +0x08 = the argument, and 0x00982D28 = 1. When the
// package named by 0x008F7EE8 is in control one pop is queued; when
// 0x008A749C is not in control it is queued for push with +0x08 and two
// zeros. Answers self. The SEH frame is not reproduced. thiscall, ret 0x4.
void* NFS_THISCALL Construct_624f50(void* self, int value) {
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A749C, __builtin_offsetof(::nfs::copy::Rdata_008A749C, field_10));
    At<int>(self, 0x8) = value;
    Global<int>(NFS_AT(trackLoadTransitionFlag)) = 1;
    if (::nfs::CodeAt<InControl624f50Fn>(0x00516b90u)(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)),
            frontend::LoadingBootPackageName())) {
        ::nfs::frontend::ScreenPackageStack::PopAs<QueuePop624f50Fn>(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)), 1);
    }
    const char* name = reinterpret_cast<const char*>(NFS_AT(rdata_008A749C));
    if (!::nfs::CodeAt<InControl624f50Fn>(0x00516b90u)(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)), name)) {
        ::nfs::frontend::ScreenPackageStack::PushAs<PushPackage624360Fn>(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)), name, At<int>(self, 0x8), 0, 0);
    }
    return self;
}

// 0x00624D30, 145 bytes. Destructor: with vtable 0x008A7410 in place it
// posts a twenty-byte message -- kind from 0x004056D0, name hash of
// 0x00891664 in the second word, size 0x14, zero, and a byte telling
// whether +0x08 is set -- then the base vtable 0x008A66F8 goes back. The
// hash comes first, as in the original. The SEH frame is not reproduced.
// thiscall with no stack words, bare ret.
void NFS_THISCALL Destroy_624d30(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A7400, __builtin_offsetof(::nfs::copy::Rdata_008A7400, field_10));
    const unsigned name = ::nfs::Named<Hash623060Fn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name))));
    const bool active = At<void*>(self, 0x8) != nullptr;
    unsigned kind;
    ::nfs::Named<GetKind624d30Fn>(&::nfs::message::MSetCopAutoSpawnMode__GetKind)(&kind);
    alignas(4) unsigned char frame[0x14];
    At<unsigned>(frame, 0x0) = kind;
    At<unsigned>(frame, 0x4) = name;
    At<unsigned>(frame, 0x8) = 0x14;
    At<unsigned>(frame, 0xc) = 0;
    At<unsigned char>(frame, 0x10) = active ? 1 : 0;
    ::nfs::Named<Deliver622860Fn>(&::nfs::frontend::Hermes_Message_Deliver)(frame);
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00625660, 139 bytes. Destructor: with vtable 0x008A7628 in place it
// posts a twenty-byte message -- kind from 0x004AE2C0, name hash of
// 0x008A7630 in the second word, size 0x14 and two zero words -- then the
// base vtable 0x008A66F8 goes back. The SEH frame is not reproduced.
// thiscall with no stack words, bare ret.
void NFS_THISCALL Destroy_625660(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A7620, __builtin_offsetof(::nfs::copy::Rdata_008A7620, field_08));
    const unsigned name = ::nfs::Named<Hash623060Fn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(terminateEventToken)));
    unsigned kind;
    ::nfs::Named<GetKind624d30Fn>(&::nfs::message::MNotifyMusicFlow__GetKind)(&kind);
    alignas(4) unsigned char frame[0x14];
    At<unsigned>(frame, 0x0) = kind;
    At<unsigned>(frame, 0x4) = name;
    At<unsigned>(frame, 0x8) = 0x14;
    At<unsigned>(frame, 0xc) = 0;
    At<unsigned>(frame, 0x10) = 0;
    ::nfs::Named<Deliver622860Fn>(&::nfs::frontend::Hermes_Message_Deliver)(frame);
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00625AD0, 125 bytes. EWorldMapOn constructor: size word +0x04 =
// 0x10, vtable 0x008A7730; when 0x00542670(0, 1, 0) allows it, queues a
// switch to 0x0089FC00 with the joy parameter of byte +0x0C of 0x0091CF90.
// Answers self. The SEH frame is not reproduced. thiscall, bare ret.
void* NFS_THISCALL Construct_625ad0(void* self) {
    auto* const eworld_map_on = static_cast<::nfs::message::EWorldMapOn*>(self);
    eworld_map_on->field_4 = 0x10;
    eworld_map_on->field_0 = NFS_AT(rdata_008A7720, __builtin_offsetof(::nfs::copy::Rdata_008A7720, field_10));
    if (::nfs::frontend::AskPhotoAllowed_542670(0, 1, 0) != 0) {
        void* holder = NFS_OBJ(bss_0091CF90, .field_00);
        const int joy = ::nfs::frontend::BitOfIndex_573020(
            static_cast<unsigned>(At<signed char>(holder, 0xc)));
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch625ad0Fn>(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089FC00)), 0, joy, 0);
    }
    return self;
}


}  // namespace nfs::message

NFS_BIND_CODE(0x00621090, nfs::message::Destroy_621090);
NFS_DIAGNOSTIC_CODE(0x00621090, nfs::message::Destroy_621090);
NFS_BIND_CODE(0x00621160, nfs::message::Visit_621160);
NFS_DIAGNOSTIC_CODE(0x00621160, nfs::message::Visit_621160);
NFS_BIND_CODE(0x00621cc0, nfs::message::Construct_621cc0);
NFS_DIAGNOSTIC_CODE(0x00621cc0, nfs::message::Construct_621cc0);
NFS_BIND_CODE(0x00621d60, nfs::message::Construct_621d60);
NFS_DIAGNOSTIC_CODE(0x00621d60, nfs::message::Construct_621d60);
NFS_BIND_CODE(0x00622b60, nfs::message::Construct_622b60);
NFS_DIAGNOSTIC_CODE(0x00622b60, nfs::message::Construct_622b60);
NFS_BIND_CODE(0x00622d20, nfs::message::Destroy_622d20);
NFS_DIAGNOSTIC_CODE(0x00622d20, nfs::message::Destroy_622d20);
NFS_BIND_CODE(0x00622fd0, nfs::message::Destroy_622fd0);
NFS_DIAGNOSTIC_CODE(0x00622fd0, nfs::message::Destroy_622fd0);
NFS_BIND_CODE(0x00623060, nfs::message::Construct_623060);
NFS_DIAGNOSTIC_CODE(0x00623060, nfs::message::Construct_623060);
NFS_BIND_CODE(0x00623140, nfs::message::Visit_623140);
NFS_DIAGNOSTIC_CODE(0x00623140, nfs::message::Visit_623140);
NFS_BIND_CODE(0x006232c0, nfs::message::Destroy_6232c0);
NFS_DIAGNOSTIC_CODE(0x006232c0, nfs::message::Destroy_6232c0);
NFS_BIND_CODE(0x006245a0, nfs::message::Construct_6245a0);
NFS_DIAGNOSTIC_CODE(0x006245a0, nfs::message::Construct_6245a0);
NFS_BIND_CODE(0x00624620, nfs::message::Destroy_624620);
NFS_DIAGNOSTIC_CODE(0x00624620, nfs::message::Destroy_624620);
NFS_BIND_CODE(0x00624f50, nfs::message::Construct_624f50);
NFS_DIAGNOSTIC_CODE(0x00624f50, nfs::message::Construct_624f50);
NFS_BIND_CODE(0x00624d30, nfs::message::Destroy_624d30);
NFS_DIAGNOSTIC_CODE(0x00624d30, nfs::message::Destroy_624d30);
NFS_BIND_CODE(0x00625660, nfs::message::Destroy_625660);
NFS_DIAGNOSTIC_CODE(0x00625660, nfs::message::Destroy_625660);
NFS_BIND_CODE(0x00625ad0, nfs::message::Construct_625ad0);
NFS_DIAGNOSTIC_CODE(0x00625ad0, nfs::message::Construct_625ad0);
