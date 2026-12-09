#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/movie_screen_transition.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/loading/events.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/string/string.h"

namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::message {
unsigned* MNotifyMovieFinished__GetKind(unsigned* out);
}

namespace nfs::frontend {
namespace {
struct MovieRequestNames {
    MovieRequestState::Name loading;
    MovieRequestState::Name tutorial;
    MovieRequestState::Name completion;
};
static_assert(sizeof(MovieRequestNames) == 0xc0);

struct MovieRequestFlags {
    volatile unsigned char active;
    volatile unsigned char hasCompletionName;
    unsigned char reserved[2];
};
static_assert(sizeof(MovieRequestFlags) == 4);

constinit MovieRequestNames movieRequestNames{"unknown", "unknown", "unknown"};
constinit MovieRequestFlags movieRequestFlags{};

MovieRequestNames& Names() {
    return movieRequestNames;
}

MovieRequestFlags& Flags() {
    return movieRequestFlags;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

MovieRequestState::Name& MovieRequestState::LoadingName() { return Names().loading; }
MovieRequestState::Name& MovieRequestState::TutorialName() { return Names().tutorial; }
MovieRequestState::Name& MovieRequestState::CompletionName() { return Names().completion; }

void MovieRequestState::CopyBounded(Name& buffer, const char* text) {
    str::CopyN(buffer, text, sizeof buffer - 1u);
    buffer[sizeof buffer - 1u] = '\0';
}

void MovieRequestState::SetActive(bool active) {
    Flags().active = active;
}

void MovieRequestState::SetHasCompletionName(bool hasName) {
    Flags().hasCompletionName = hasName;
}

// 0x0056B5B0 returns the flag in AL without modifying the rest of EAX.
__attribute__((naked, noipa)) unsigned char LoadingTransitionFlag() {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(movieRequestFlags.active)
        : "eax");
}

// FinishAndNotify 0x0056B6A0: void cdecl0, RET0. Complete the movie
// before notifying the newly exposed screen and scheduling its fade-in.
void MovieScreenTransition::CompleteAndNotify() {
    NotifyAndPopMovie();
    PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0xc3960eb9u),
        MovieRequestState::CompletionName(), 0xff);
    StartFadeIn();
}

// Keep the stack-local message alive through dispatch and the subsequent pop.
// The engine global is read after dispatch, as in the original operation.
void MovieScreenTransition::NotifyAndPopMovie() {
    using KindFn = unsigned*(unsigned*);
    using DispatchFn = void NFS_THISCALL(void*, unsigned);
    using PopScreensFn = void NFS_THISCALL(void*, int);
    MovieRequestState::SetActive(false);
    unsigned kind;
    ::nfs::Named<KindFn>(&::nfs::message::MNotifyMovieFinished__GetKind)(&kind);
    unsigned message[4];
    message[0] = kind;
    message[1] = 0;
    message[2] = 0x10;
    message[3] = 0;
    ::nfs::CodeAt<DispatchFn>(0x00654af0u)(message, 0x20d60dbfu);
    ::nfs::frontend::ScreenPackageStack::PopAs<PopScreensFn>(NFS_OBJ(publishedFrontendController), 0);
}

// Allocation precedes conditional construction; this retains the existing
// manual normal-path policy, without adding ownership or unwind behavior.
void MovieScreenTransition::StartFadeIn() {
    using AllocateFn = void*(unsigned);
    void* const block = ::nfs::Named<AllocateFn>(&::nfs::memory::BumpAllocate)(0xc);
    if (block != nullptr) {
        ::nfs::frontend::FadeScreenEvent::Construct(block, 0);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056b6a0, nfs::frontend::MovieScreenTransition::CompleteAndNotify);
NFS_DIAGNOSTIC_CODE(0x0056b6a0, nfs::frontend::MovieScreenTransition::CompleteAndNotify);
NFS_BIND_CODE(0x0056b5b0, nfs::frontend::LoadingTransitionFlag);
NFS_DIAGNOSTIC_CODE(0x0056b5b0, nfs::frontend::LoadingTransitionFlag);
