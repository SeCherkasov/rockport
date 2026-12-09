#pragma once
#include <array>
#include <span>
namespace nfs::audio {
// Address-free state of4F17F0's actual six-word authored envelope. The owner
// supplies its real gate and modifiers, and samples progress before Advance.
struct NativeMixEnvelope {
    unsigned input=0;
    std::array<unsigned,6> record{};
    float clock=0,releaseStart=0;
    int interrupted=0,initialDb=-10000,level=0,progress=32767,db=0;
    void Advance(float milliseconds,int gate);
    void ApplyModifiers(std::span<const int>);
};
}
