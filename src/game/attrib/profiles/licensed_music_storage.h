#pragma once

#include <cstddef>

namespace nfs::attrib {

struct __attribute__((may_alias)) LicensedTrack {
    const char* artist;
    const char* title;
    const char* album;
    const char* context;
    unsigned previewValue;
};
static_assert(sizeof(LicensedTrack) == 0x14);
static_assert(offsetof(LicensedTrack, previewValue) == 0x10);

namespace detail {

struct __attribute__((may_alias)) LicensedMusicStorage {
    unsigned reserved;
    LicensedTrack** first;
    LicensedTrack** last;
    LicensedTrack** end;

    void Reset() volatile;
    void ReleaseArray();
};
static_assert(sizeof(LicensedMusicStorage) == 0x10);
static_assert(offsetof(LicensedMusicStorage, first) == 4);
static_assert(offsetof(LicensedMusicStorage, last) == 8);
static_assert(offsetof(LicensedMusicStorage, end) == 0x0c);
extern volatile LicensedMusicStorage licensedMusicStorage __asm__("licensedMusicStorage");

}  // namespace detail
}  // namespace nfs::attrib
