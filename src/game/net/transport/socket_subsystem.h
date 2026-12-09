#pragma once

namespace nfs::net {

enum class SocketQuery : unsigned {
    Open = 0x6f70656eu,
    Address = 0x61646472u,
    Bound = 0x62626e64u,
    Connection = 0x636f6e6eu,
    HardwareAddress = 0x6d616378u,
    Online = 0x6f6e6c6eu,
    Plugin = 0x706c7567u,
    Type = 0x74797065u,
};

// Starts the shared socket event service and owns its enable flags.
class SocketSubsystem {
public:
    static int __attribute__((force_align_arg_pointer)) Start();
    static int __attribute__((force_align_arg_pointer)) Stop();
    static int __attribute__((noipa, force_align_arg_pointer))
        Query(SocketQuery key, void* hardwareAddress = nullptr);
    static int RaiseFlags();
    static int LowerFlags();
};

}  // namespace nfs::net
