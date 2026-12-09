#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/career_event_result_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::frontend {
unsigned char NFS_THISCALL FormatThenPost_58e520(void*, unsigned char);
bool VersionMatches_56dc00();
bool Matches_514da0(const void*, const void*);
bool Matches_514df0(void*, const void*);
void SelectEntryByKey(void*, const void*, char);
void* NFS_THISCALL EShowResults_EShowResults(void*, unsigned, unsigned char);

namespace {
template<class T> T Read(const void* owner, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(owner) + offset);
}
void* Session() {
    return *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
void* Database() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
}
void* Screens() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
int IntroCount() {
    return static_cast<const volatile PursuitData&>(CurrentPursuitData()).field_20;
}
} // namespace

// The message word is reused for the event allocation at 5A7E1B. State0 is
// still armed at native normal RET; completed suppresses only the runtime's
// additional normal cleanup invocation, without clearing that actual state.
struct CareerEventResultScreen::ResultMessage {
    CareerEventResultScreen* self;
    unsigned message;
    volatile unsigned* messageHome;
    volatile int* nativeState;
    volatile bool completed;

    static void Run(void* payload) {
        auto& work = *static_cast<ResultMessage*>(payload);
        auto* const self = work.self;
        if (work.message == 0x35f8620bu) {
            FormatThenPost_58e520(self, 0);
        } else if (work.message == 0x0d3c3de7u) {
            if (Read<unsigned char>(self, 0x34) == 0) {
                static_cast<volatile CareerEventResultScreen*>(self)->field_34 = 1;
                if (IntroCount() > 0) {
                    FormatThenPost_58e520(self, 1);
                    work.completed = true;
                    return;
                }
            }
            void* const session = Session();
            auto* const parameters = session != nullptr
                ? Read<race::RaceParameters*>(session, 0x1968) : nullptr;
            bool pursuit = false;
            if (parameters != nullptr && parameters->ReadFlag(0x2b1f54f6u, 7u) != 0) {
                // Native loads this word into ECX, but the accepted provider
                // has no receiver parameter. Keep the own volatile read.
                (void)Database();
                pursuit = !VersionMatches_56dc00();
            }
            if (pursuit) self->AdvancePursuitTicker();
            else self->AdvanceMilestoneTicker();
        } else if (work.message == 0x406415e3u) {
            ScreenPackageStack::Pop(Screens(), 1);
            void* const event = memory::BumpAllocate(0x10);
            *work.messageHome = reinterpret_cast<unsigned>(event);
            *work.nativeState = 0;
            if (event != nullptr) EShowResults_EShowResults(event, 1, 0);
        } else if (work.message == 0xc98356bau) {
            const auto key = reinterpret_cast<const void*>(0x5079c8f8u);
            if (Matches_514da0(Read<void*>(self, 0x2c), key) &&
                !Matches_514df0(Read<void*>(self, 0x2c), key)) {
                const unsigned position = Read<unsigned>(self, 0x3c);
                void* const node = Read<void*>(self, 0x2c);
                SelectEntryByKey(node, reinterpret_cast<const void*>(position), 1);
            }
        }
        work.completed = true;
    }

    static void Cleanup(void* payload) {
        auto& work = *static_cast<ResultMessage*>(payload);
        if (work.completed || *work.nativeState < 0) return;
        *work.nativeState = -1;
        // 873AC0 reads original S4 late. The native action passes both the
        // pointer and the 0x10 charge to the accepted cdecl arena boundary.
        void* const event = reinterpret_cast<void*>(*work.messageHome);
        CodeAt<void*(void*, unsigned)>(0x00627420u)(event, 0x10);
    }
};

void CareerEventResultScreen::HandleMessageIncoming(CareerEventResultScreen* self,
    unsigned message, volatile unsigned* messageHome, volatile int* nativeState) {
    ResultMessage work{self, message, messageHome, nativeState, false};
    platform::RunWithRuntimeCleanup(ResultMessage::Run, ResultMessage::Cleanup, &work);
}

void CareerEventResultScreen::HandleMessage(unsigned message) {
    volatile unsigned messageHome = message;
    volatile int state = -1;
    HandleMessageIncoming(this, message, &messageHome, &state);
}

// TC4/RET16. E is original ESP; preserve the native saved-ESI cell at E-16,
// original S4 at E+4, and state at E-4. The remaining three words are untouched.
void NFS_THISCALL CareerEventResultScreen::HandleMessageEntry(
    CareerEventResultScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "subl $12, %%esp\n\t"
        ".cfi_def_cfa_offset 16\n\t"
        "movl $-1, 8(%%esp)\n\t"
        "movl 16(%%esp), %%eax\n\t"
        "pushl %%esi\n\t"
        ".cfi_def_cfa_offset 20\n\t"
        ".cfi_offset 6, -20\n\t"
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 24\n\t"
        ".cfi_offset 5, -24\n\t"
        "movl %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "andl $-16, %%esp\n\t"
        "leal 16(%%ebp), %%edx\n\t"
        "pushl %%edx\n\t"
        "leal 24(%%ebp), %%edx\n\t"
        "pushl %%edx\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "movl %%ebp, %%esp\n\t"
        ".cfi_def_cfa 4, 24\n\t"
        "popl %%ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa_offset 20\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_def_cfa_offset 16\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_def_cfa_offset 4\n\t"
        "ret $16\n\t"
        : : "i"(&CareerEventResultScreen::HandleMessageIncoming) : "memory");
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x005a7d20, nfs::frontend::CareerEventResultScreen::HandleMessageEntry);
NFS_DIAGNOSTIC_CODE(0x005a7d20, nfs::frontend::CareerEventResultScreen::HandleMessageEntry);
