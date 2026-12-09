#pragma once

#include "core/original.h"

namespace nfs::net {

// Typed boundary for the TAPI imports. Slots are read at each call.
struct TapiApi {
    using Callback = void NFS_STDCALL(unsigned, unsigned, void*, unsigned,
                                      unsigned, unsigned);
    static long NFS_STDCALL Open(unsigned app, unsigned device, unsigned* line,
                                 unsigned api, unsigned ext, unsigned instance,
                                 unsigned privileges, unsigned media,
                                 const void* params);
    static long NFS_STDCALL NegotiateVersion(unsigned app, unsigned device,
                                             unsigned low, unsigned high,
                                             unsigned* version, void* extension);
    static long NFS_STDCALL Close(unsigned line);
    static long NFS_STDCALL DeviceId(unsigned line, unsigned address,
                                     unsigned call, unsigned select, void* out,
                                     const char* device_class);
    static long NFS_STDCALL MakeCall(unsigned line, unsigned* call,
                                     const char* destination, unsigned country,
                                     const void* params);
    static long NFS_STDCALL Answer(unsigned call, const char* info, unsigned size);
    static long NFS_STDCALL DeviceCapabilities(unsigned app, unsigned device,
                                               unsigned api, unsigned ext,
                                               void* caps);
    static long NFS_STDCALL Initialize(unsigned* app, void* instance,
                                       Callback* callback, const char* name,
                                       unsigned* devices);
    static long NFS_STDCALL Shutdown(unsigned app);
};

}  // namespace nfs::net
