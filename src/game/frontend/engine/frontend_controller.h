#pragma once

#include <cstddef>

namespace nfs::frontend {
struct FEngine;

// The controller owns one engine allocation; modal state uses the byte at +4.
struct FEController {
    FEngine* engine;
    unsigned char field_4;
    unsigned char unk_5[3];

    void Initialize();
    void Destroy();
    FEController* Delete(unsigned flags);
    void NotifyPackagesChanged();
    static FEController* Current();
    static void EnsureCreated();
    static void ReleaseCurrent();
};

static_assert(sizeof(FEController) == 8);
static_assert(offsetof(FEController, engine) == 0);
static_assert(offsetof(FEController, field_4) == 4);
}  // namespace nfs::frontend
