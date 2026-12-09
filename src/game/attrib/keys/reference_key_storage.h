#pragma once

#include "game/attrib/keys/reference_key.h"

namespace nfs::attrib::detail {

inline constexpr auto contiguousReferenceKeyCount =
    static_cast<unsigned>(ReferenceKey::Induction) + 1;
using ContiguousReferenceKeys = volatile unsigned[contiguousReferenceKeyCount];
extern ContiguousReferenceKeys contiguousReferenceKeys
    __asm__("contiguousReferenceKeys");
extern volatile unsigned nitrousReferenceKey __asm__("nitrousReferenceKey");
extern volatile unsigned rigidBodyReferenceKey __asm__("rigidBodyReferenceKey");

}  // namespace nfs::attrib::detail
