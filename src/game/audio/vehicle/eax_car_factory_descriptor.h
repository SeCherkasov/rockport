#pragma once

#include "game/audio/registry/audio_factory_tag.h"

namespace nfs::audio {

struct EaxCarFactoryDescriptor {
    AudioFactoryTag tag;
    const char* className;
    AudioFactoryTag* parent;
    void* (*create)();
};
static_assert(offsetof(EaxCarFactoryDescriptor, tag) == 0);
static_assert(offsetof(EaxCarFactoryDescriptor, className) == 4);
static_assert(offsetof(EaxCarFactoryDescriptor, parent) == 8);
static_assert(offsetof(EaxCarFactoryDescriptor, create) == 12);
static_assert(sizeof(EaxCarFactoryDescriptor) == 16);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern EaxCarFactoryDescriptor eaxCarFactoryDescriptor;
#endif

EaxCarFactoryDescriptor& GetEaxCarFactoryDescriptor();

}  // namespace nfs::audio
