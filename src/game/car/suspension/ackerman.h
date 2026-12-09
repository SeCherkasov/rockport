#pragma once
namespace nfs::car {
struct __attribute__((may_alias)) AckermanAxle {
    unsigned char unk_00[0x20];
    volatile float spread;
    unsigned char unk_24[0x30];
    volatile float base;
};
void ComputeAckerman(const AckermanAxle&, float turns, const void* basis, float* first, float* second);
} // namespace nfs::car
