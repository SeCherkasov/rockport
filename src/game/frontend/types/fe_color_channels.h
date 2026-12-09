#pragma once

namespace nfs::frontend {

struct __attribute__((may_alias)) FEColorChannels {
    int components[4];

    FEColorChannels* AssignPacked(unsigned value) {
        volatile int* const fields = components;
        fields[3] = static_cast<int>(value >> 24);
        fields[2] = static_cast<int>((value >> 16) & 0xffu);
        fields[1] = static_cast<int>((value >> 8) & 0xffu);
        fields[0] = static_cast<int>(value & 0xffu);
        return this;
    }

    unsigned PackClamped() const {
        // Preserve the native read order and the in-range byte reload.
        const unsigned third = ClampedComponent(2);
        const unsigned second = ClampedComponent(1);
        const unsigned first = ClampedComponent(0);
        const unsigned fourth = ClampedComponent(3);
        return (fourth << 24) | (third << 16) | (second << 8) | first;
    }

private:
    unsigned ClampedComponent(unsigned index) const {
        const volatile int& component = components[index];
        const int value = component;
        if (value < 0) {
            return 0;
        }
        if (value > 255) {
            return 255;
        }
        return *reinterpret_cast<const volatile unsigned char*>(&component);
    }
};

static_assert(sizeof(FEColorChannels) == 0x10);

}  // namespace nfs::frontend
