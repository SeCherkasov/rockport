#pragma once

namespace nfs::anim {
// The four independently timed door fades borrow five published word banks.
// This interface owns no allocation and makes no claim about their producers.
struct DoorFadeChannels {
    // Physical cdecl1 boundary: step is a float's unchanged DWORD packet.
    static void Advance(unsigned step);
    // The boundary lends original S4, read again for each active channel.
    static void AdvanceArgument(const volatile unsigned* step);
};
} // namespace nfs::anim
