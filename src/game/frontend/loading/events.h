#pragma once

#include <cstddef>
#include "game/message/events/arena.h"

namespace nfs::frontend {
unsigned char LoadingTransitionFlag();

struct LoadingScreenEvent {
    message::QueuedEvent base;
    unsigned mode;
    static const char* SetPackageName(const char* package);
    static LoadingScreenEvent* Construct(void* storage, unsigned mode);
    static const char* CurrentPackageName();
    static void FromMessage(const unsigned* message);
};
struct FadeScreenEvent {
    message::QueuedEvent base;
    unsigned char kind;
    unsigned char unk_09[3];
    static FadeScreenEvent* Construct(void* storage, unsigned char kind);
    static void* FromMessage(const void* message);
};
static_assert(sizeof(LoadingScreenEvent) == 12);
static_assert(offsetof(LoadingScreenEvent, mode) == 8);
static_assert(sizeof(FadeScreenEvent) == 12);
static_assert(offsetof(FadeScreenEvent, kind) == 8);
}  // namespace nfs::frontend
