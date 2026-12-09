#pragma once

#include <cstddef>
#include "core/hook.h"
#include "core/original.h"
#include "game/message/events/arena.h"

namespace nfs::frontend {
// EQuitToFE: constructor62FE40 installs table8A723C and a 0x10 arena charge.
struct __attribute__((may_alias)) QuitToFrontendEvent {
    message::QueuedEvent base;
    unsigned garageType;
    const char* requestedPackage;

    static QuitToFrontendEvent* Construct(void* storage, unsigned garageType,
                                          const char* requestedPackage);
    static QuitToFrontendEvent* NFS_THISCALL ConstructEntry(void*, unsigned, const char*)
        __attribute__((naked, noipa));
    // Existing native callback reply: self, or the advanced cursor on null.
    static void* FromMessage(void*) __attribute__((naked, noipa));
    void Destroy();
    static QuitToFrontendEvent* NFS_THISCALL DeleteEntry(QuitToFrontendEvent* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer));

private:
    struct ConstructionFrame;
    struct Construction;
    struct FactoryFrame;
    struct Factory;
    static QuitToFrontendEvent* ConstructIncoming(QuitToFrontendEvent*, ConstructionFrame*,
                                                 volatile unsigned*)
        __attribute__((noinline, noipa, force_align_arg_pointer));
    static void* FromMessageIncoming(FactoryFrame*, volatile unsigned*)
        __attribute__((noinline, noipa, force_align_arg_pointer));
    static void RunConstruction(void*);
    static void ReleaseConstruction(void*);
    static void ReleaseConstructionBase(void*);
    static void ReleasePendingFade(void*);
    static void RunFactory(void*);
    static void ReleaseFactory(void*);
    struct DestructionFrame;
    struct Destruction;
    static void DestroyIncoming(QuitToFrontendEvent*, DestructionFrame*)
        __attribute__((noinline, noipa, force_align_arg_pointer));
    static void RunDestruction(void*);
    static void ReleaseBase(void*);
    void SelectDestination(DestructionFrame&);
    void SelectCareerDestination();
    void SelectCareerSubmenu();
    void FinishTransition();
};
static_assert(offsetof(QuitToFrontendEvent, base) == 0);
static_assert(offsetof(QuitToFrontendEvent, garageType) == 8);
static_assert(offsetof(QuitToFrontendEvent, requestedPackage) == 0xc);
static_assert(sizeof(QuitToFrontendEvent) == 0x10);
} // namespace nfs::frontend
