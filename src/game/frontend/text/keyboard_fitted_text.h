#pragma once

#include "game/frontend/text/fekeyboard.h"

namespace nfs::frontend {
// Actual 180h-byte native data region, ending immediately below the caller's
// return address. Only the two width cells are initialized by the fitting stage.
struct __attribute__((may_alias)) KeyboardFittedTextFrame {
    float roundedWidth;             // S-180
    int width;                      // S-17c
    char masked[0x40];              // S-178
    unsigned short wide[0x9c];      // S-138
};
static_assert(offsetof(KeyboardFittedTextFrame, width) == 4);
static_assert(offsetof(KeyboardFittedTextFrame, masked) == 8);
static_assert(offsetof(KeyboardFittedTextFrame, wide) == 0x48);
static_assert(sizeof(KeyboardFittedTextFrame) == 0x180);

// Native masked-format and conversion outgoing cells. Conversion source is
// published before clearing firstVisibleUnit; conditional saved EBX/EBP/EDI
// replace the last three words only after conversion has completed.
struct __attribute__((may_alias)) KeyboardFittedPreparation {
    unsigned publishedString;       // S-198
    unsigned publishedFormat;       // S-194
    unsigned destination;           // S-190
    unsigned capacityOrDestination; // S-18c
    unsigned source;                // S-188
};
static_assert(sizeof(KeyboardFittedPreparation) == 20);

// Four measure words at S-1a0..S-194. cut is also the single FindKeyed/Length
// outgoing word; {limit,cut} later carries PublishWide's {string,source}.
struct __attribute__((may_alias)) KeyboardFittedMeasurePacket {
    unsigned text;
    unsigned style;
    unsigned limit;
    unsigned cut;
};
static_assert(sizeof(KeyboardFittedMeasurePacket) == 16);
}  // namespace nfs::frontend
