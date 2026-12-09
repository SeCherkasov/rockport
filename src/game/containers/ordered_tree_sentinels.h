#pragma once

#include "game/containers/ordered_tree.h"

namespace nfs::containers {

// Allocation extent and marker position are independent: the 0x30-byte
// policy, for example, places its color byte at 0x28. Payload stays untouched.
struct OrderedTreeSentinelPolicy {
    unsigned allocationBytes;
    unsigned colorOffset;
    const char* allocationTag;
};

OrderedTreeLinks* AllocateOrderedTreeSentinel(
    const OrderedTreeSentinelPolicy& policy);

void* AllocateSentinel_5047f0();
void* AllocateSentinel_5048f0();
void* AllocateSentinel_5e6a30();
void* AllocateSentinel_5e6b90();
void* AllocateSentinel_5e6c40();
void* AllocateSentinel_5e6dc0();
void* AllocateSentinel_5e6e80();
void* AllocateSentinel_60cac0();
void* AllocateSentinel_60cc50();
void* AllocateSentinel_60cd30();
void* AllocateSentinel_65cfa0();
void* AllocateSentinel_675a10();
void* AllocateSentinel_675ab0();
void* AllocateSentinel_675b80();
void* AllocateSentinel_6a63a0();
void* AllocateSentinel_6efef0();
void* AllocateSentinel_72b5c0();
void* AllocateSentinel_74cd10();
void* AllocateSentinel_771d20();
void* AllocateSentinel_771e00();
void* AllocateSentinel_771eb0();
void* AllocateSentinel_771f50();
void* AllocateSentinel_772030();
void* AllocateSentinel_792860();
void* AllocateSentinel_41c8a0();
void* AllocateSentinel_594520();
void* AllocateSentinel_594570();
void* AllocateSentinel_5945c0();
void* AllocateSentinel_63fe90();
void* AllocateSentinel_6dd6f0();
void* AllocateSentinel_77a230();

}  // namespace nfs::containers
