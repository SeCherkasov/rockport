#pragma once

#include <cstddef>
#include "platform/render/resources.h"

namespace nfs::render::detail {

using PresentationRecord = platform::render::Presentation;

struct ClientAreaRect {
    int left;
    int top;
    int right;
    int bottom;
};
static_assert(sizeof(ClientAreaRect) == 16);

extern constinit PresentationRecord presentationRecord;
extern constinit ClientAreaRect clientAreaRect;

inline ClientAreaRect* ClientAreaStorage() {
    return &clientAreaRect;
}

inline PresentationRecord& Presentation() {
    return presentationRecord;
}

} // namespace nfs::render::detail
