#pragma once

namespace nfs::net {

class NetworkWordOrder final {
public:
    static constexpr unsigned short Reverse16(unsigned short value) {
        return static_cast<unsigned short>((value << 8) | (value >> 8));
    }
    static constexpr unsigned Reverse32(unsigned value) {
        return (value << 24) | ((value & 0x0000ff00u) << 8) |
               ((value >> 8) & 0x0000ff00u) | (value >> 24);
    }

    // Native 83FAA0/866D60 also write their incoming low word and retain EAX[31:16].
    __attribute__((naked)) static unsigned Reverse16Entry(unsigned value);
    // Native 83FA50/866D10 retain EAX[31:16] without writing the argument cell.
    __attribute__((naked)) static unsigned Reverse16ValueEntry(unsigned value);
    __attribute__((naked)) static unsigned Reverse32ValueEntry(unsigned value);
    // Native 83FAC0/866D80 write their incoming DWORD and preserve ECX/EDX.
    __attribute__((naked)) static unsigned Reverse32Entry(unsigned value);
};

} // namespace nfs::net
