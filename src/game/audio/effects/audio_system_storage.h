#pragma once

#include <cstddef>

namespace nfs::audio {

struct EAXSound;

struct AudioSystemStorage {
    EAXSound* current;
    unsigned char unknown04[0x10];
};
static_assert(offsetof(AudioSystemStorage, current) == 0);
static_assert(offsetof(AudioSystemStorage, unknown04) == 4);
static_assert(sizeof(AudioSystemStorage) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioSystemStorage audioSystemStorage __asm__("audioSystemStorage");
#endif

}  // namespace nfs::audio
