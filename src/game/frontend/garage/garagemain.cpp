#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/screens/garage_screen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Commit_58ffa0(void* self, int kind);
void Teardown_57eca0();
void* FieldOfNamed_591e90(const char* name);
}  // namespace nfs::frontend


// Small bodies around the garage screen ("GarageMain.fng" at 0x0089B2C8).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline const char* GarageText() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8));
}

// 0x00591E90 (frontend/lists.cpp): cdecl, one word.
using Field7a20b0Fn = void*(const char* name);
// 0x0058FFA0 (frontend/fe2helpers4.cpp): thiscall, one word, `ret 0x4`.
using Commit7a3af0Fn = void NFS_THISCALL(void* self, int kind);
// 0x0057ECA0 (frontend/screenglobals.cpp): cdecl, nothing on the stack.
using Start7a3af0Fn = void();


unsigned __attribute__((noinline, noipa, force_align_arg_pointer))
StartRaceBorrowed(volatile unsigned char* modeWord) {
    ::nfs::frontend::FEManager* const manager =
        ::nfs::frontend::FEManager::Current();
    manager->allowControllerPromptsDuringSimulation = *modeWord;
    ::nfs::Named<Commit7a3af0Fn>(&::nfs::frontend::Commit_58ffa0)(
        NFS_OBJ(bss_0091CF90, .field_00), 1);
    unsigned teardownEax;
    const Start7a3af0Fn* const teardown =
        ::nfs::Named<Start7a3af0Fn>(&::nfs::frontend::Teardown_57eca0);
    asm volatile("call *%1" : "=a"(teardownEax) : "r"(teardown)
                 : "ecx", "edx", "cc", "memory");
    return teardownEax;
}

}  // namespace

// 0x007A1FF0, 22 bytes. 1 when the object at +0x34 exists and its word at
// +0x574 is set, else 0 (the original writes al only; the full word here).
// Thiscall, no stack words, bare `ret`.
unsigned NFS_THISCALL HasEntry_7a1ff0(void* self) {
    void* const inner = At<void*>(self, 0x34);
    if (inner == nullptr) {
        return 0u;
    }
    return At<unsigned>(inner, 0x574) != 0u ? 1u : 0u;
}

// 0x007A20B0, 20 bytes. 1 when 0x00591E90 finds something under
// "GarageMain.fng", else 0 (`neg; sbb; neg`). Cdecl, bare `ret`.
int HasGarage_7a20b0() {
    return ::nfs::Named<Field7a20b0Fn>(&::nfs::frontend::FieldOfNamed_591e90)(GarageText()) != nullptr
               ? 1
               : 0;
}

// 0x007A2920, 27 bytes. Queues message 0x0AD4BBDC for "GarageMain.fng"
// with 0xFF on the manager stored at 0x0091CADC (0x00516C50); its answer
// is left in eax. Cdecl, bare `ret`.
void* QueueGarage_7a2920() {
    return PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x0ad4bbdcu),
        GarageText(), 0xff);
}

// 0x007A2940, 27 bytes. The same with message 0x18883F75. Cdecl, bare
// `ret`.
void* GarageMainScreen::QueueReturnEvent() {
    return PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x18883f75u),
        GarageText(), 0xff);
}

// 0x007A2B50, 24 bytes. With the object at +0x10 present, the integer at
// its +0x24 times the float at 0x0089F71C (0.25f), truncated through
// _ftol (tail jump at 0x007A2B60); 0 otherwise. Thiscall, no stack words,
// bare `ret`.
int NFS_THISCALL Quarter_7a2b50(void* self) {
    void* const inner = At<void*>(self, 0x10);
    if (inner == nullptr) {
        return 0;
    }
    return ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(At<int>(inner, 0x24)) *
                          NFS_OBJ(rdata_0089F71C, .field_00));
}

void GarageScreen::StartRace(unsigned char mode) {
    (void)StartRaceBorrowed(&mode);
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
StartRaceEntry(GarageScreen*, unsigned char) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret $4\n\t"
        : : [body] "i"(&StartRaceBorrowed) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a1ff0, nfs::frontend::HasEntry_7a1ff0);
NFS_DIAGNOSTIC_CODE(0x007a1ff0, nfs::frontend::HasEntry_7a1ff0);
NFS_BIND_CODE(0x007a20b0, nfs::frontend::HasGarage_7a20b0);
NFS_DIAGNOSTIC_CODE(0x007a20b0, nfs::frontend::HasGarage_7a20b0);
NFS_BIND_CODE(0x007a2920, nfs::frontend::QueueGarage_7a2920);
NFS_DIAGNOSTIC_CODE(0x007a2920, nfs::frontend::QueueGarage_7a2920);
NFS_BIND_CODE(0x007a2940, nfs::frontend::GarageMainScreen::QueueReturnEvent);
NFS_DIAGNOSTIC_CODE(0x007a2940, nfs::frontend::GarageMainScreen::QueueReturnEvent);
NFS_BIND_CODE(0x007a2b50, nfs::frontend::Quarter_7a2b50);
NFS_DIAGNOSTIC_CODE(0x007a2b50, nfs::frontend::Quarter_7a2b50);
NFS_BIND_CODE(0x007a3af0, nfs::frontend::StartRaceEntry);
NFS_DIAGNOSTIC_CODE(0x007a3af0, nfs::frontend::StartRaceEntry);
