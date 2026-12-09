#pragma once

namespace nfs::net {

class SocketOperationResult final {
public:
    __attribute__((noipa, force_align_arg_pointer))
    static int Map(int result, int error);
    // Samples Winsock error unconditionally, before reading the original
    // result argument. Successful results still perform that sampling.
    __attribute__((naked, noipa)) static int MapLastError(int result);
    // Native 84A840 reads EAX/ECX, has no stack arguments and keeps EDX/ECX.
    __attribute__((naked, noipa)) static int MapNative();
};

} // namespace nfs::net
