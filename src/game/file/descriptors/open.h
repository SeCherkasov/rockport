#pragma once

#include "game/file/streams/stream.h"

namespace nfs::file {
class DescriptorOpen {
public:
    // Allocate publishes taken/out before opening the system handle. Its
    // caller owns the allocated descriptor's section, including on failure.
    static int OpenLocked(int* taken, int* out, const char* path,
                          int flags, int sharing, int permissions);
    static int OpenShared(const char* path, int flags, int sharing, int permissions);
    static int Open(const char* path, int flags, int permissions);
    // The native cdecl fronts fetch the permissions word regardless of flags.
    static int OpenVariadic(const char* path, int flags, ...);
    static int OpenSharedVariadic(const char* path, int flags, int sharing, ...);
    static Stream* OpenByMode(const char* filename, const char* mode,
                              int sharing, Stream* stream);
};
}  // namespace nfs::file
