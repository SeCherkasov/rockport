#pragma once
#include "core/original_data/copy.h"
namespace nfs::copy {
// Shared POD for the original mutable block; no pointer-bearing declarations.
struct __attribute__((packed)) Data_008FAE20 {
    float field_00;
    uint32_t unk_04;
    uint32_t unk_08[4];
};
static_assert(sizeof(Data_008FAE20)==24);
static_assert(offsetof(Data_008FAE20,unk_04)==4);
extern Data_008FAE20 data_008FAE20 __asm__("data_008FAE20");
}
namespace nfs::attrib {
void CopyFogSunColour(float destination[4]);
}
