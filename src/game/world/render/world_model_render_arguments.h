#pragma once

#include "game/world/render/world_model.h"

namespace nfs::world {
// Physical entries borrow these caller cells; callbacks may replace their values.
struct __attribute__((may_alias)) WorldModel::DrawArguments {
    void* volatile item;
    void* volatile view;
    unsigned volatile flags;
    void* volatile attachment;
    const void* volatile matrix;
};
struct __attribute__((may_alias)) WorldModel::NodeArguments {
    void* volatile tree;
    unsigned volatile index;
    void* volatile view;
    unsigned volatile flags;
    void* volatile attachment;
    const void* volatile matrix;
};
struct __attribute__((may_alias)) WorldModel::RenderArguments {
    void* volatile view;
    unsigned volatile flags;
};
}  // namespace nfs::world
