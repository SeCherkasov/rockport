#pragma once

#include "game/render/models/scene_model.h"
#include <cstddef>

namespace nfs::render {
// The legacy front borrows these physical caller cells. In particular the
// material fallback updates lightContext and later callbacks reread the flags.
struct __attribute__((may_alias)) ModelRenderArguments {
    SceneModel* volatile model;
    void* volatile transform;
    void* volatile lightContext;
    unsigned volatile flags;
    void* volatile attachment;
};
static_assert(sizeof(ModelRenderArguments) == 20);
static_assert(offsetof(ModelRenderArguments, lightContext) == 8);
static_assert(offsetof(ModelRenderArguments, flags) == 12);
static_assert(offsetof(ModelRenderArguments, attachment) == 16);
}
