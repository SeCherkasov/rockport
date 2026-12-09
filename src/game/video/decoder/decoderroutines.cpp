#include "game/video/vp6/vp6_block_routines.h"
#include "game/video/decoder/vp6_decoder_routines.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void SpreadWordTable_8129be(void);
}  // namespace nfs::video



// 0x00801939, 872 bytes -- which of three families of block routines the video
// decoder is going to run on this processor. Twenty-seven slots between
// 0x009C6A78 and 0x009C6AE0 are function pointers, and this is the only place
// that fills them in; everything downstream of it calls through the slots.
//
// cdecl, no arguments, bare `ret`. The probe at 0x008066BB answers through
// three out-parameters, and the three are a ladder rather than a set: the
// slowest path has only the first of them set, the middle one the first two,
// the fastest all three. The original tests the third first and the first
// second, so the ladder is read from the top down, and that is the order here.
//
// The two upper families share twenty-one of their twenty-seven entries with
// each other and none with the bottom one -- which is why the table is written
// out three times rather than patched. Both of them run 0x008129BE first: it
// spreads the word table the block routines of those two families read, and
// the bottom family does not read it.
//
// The slot at 0x009C6A80 of the bottom family holds 0x00801CA1, which is the
// address one past the end of this very body. That is not a mistake of the
// disassembly: the routine that lives there is the next one in the image.

namespace nfs::video {
constinit Vp6DecoderRoutines g_vp6DecoderRoutines{};

namespace {

template <class Routine>
__attribute__((always_inline)) inline void Install(Routine*& slot, unsigned address) {
    static_cast<Routine* volatile&>(slot) = CodeAddress<Routine*>(address);
}

template <class Routine>
inline void Install(Routine*& slot, Routine* callback) {
    static_cast<Routine* volatile&>(slot) = callback;
}

__attribute__((always_inline)) inline void Install(unsigned& slot, unsigned address) {
    static_cast<volatile unsigned&>(slot) = CodeAddress(address);
}

// 0x008129BE -- spreads the word table the two upper families read. Ours;
// nfs::video::SpreadWordTable_8129be.
using SpreadFn = void();

}  // namespace

void PublishDecoderRoutines_801939() {
    int first = 0;
    int second = 0;
    int third = 0;
    Vp6BlockRoutines::ReadFeatures(&first, &second, &third);
    auto& routines = Vp6DecoderRoutines::Current();

    if (third != 0) {
        ::nfs::Named<SpreadFn>(&::nfs::video::SpreadWordTable_8129be)();
        Install(routines.filterVerticalTableEdge, 0x00814596u);
        Install(routines.filterHorizontalTableEdge, 0x008147bdu);
        Install(routines.responseTable, 0x0081455fu);
        Install(routines.filterLimitAddress, 0x00808f07u);
        Install(routines.copyFilteredBlock, 0x00814256u);
        Install(routines.smoothWeightedBlock, 0x00813f59u);
        Install(routines.filterBandLow, 0x00810b38u);
        Install(routines.filterBandHigh, 0x0081189au);
        Install(routines.filterPredictionBand, 0x0080b6beu);
        Install(routines.filterVerticalLoopEdge, 0x00813b0fu);
        Install(routines.filterHorizontalLoopEdge, 0x00813db1u);
        Install(routines.scaleRow1To2, 0x00813a4eu);
        Install(routines.scaleRow3To5, 0x0081330eu);
        Install(routines.scaleRow4To5, 0x008133d8u);
        Install(routines.fillMiddleRow1To2, 0x008139d9u);
        Install(routines.copyLastRow1To2, 0x00813a2fu);
        Install(routines.fillInnerRows3To5, 0x00813746u);
        Install(routines.fillLastRow3To5, 0x008138b4u);
        Install(routines.fillInnerRows4To5, 0x008134c0u);
        Install(routines.fillLastRow4To5, 0x00813626u);
        Install(routines.filterVerticalEdge8, 0x008129f2u);
        Install(routines.filterHorizontalEdge8, 0x00812c5fu);
        Install(routines.filterHorizontalPrediction, 0x00812dbfu);
        Install(routines.filterVerticalPrediction, 0x0081312du);
        Install(routines.combineLuma, 0x008128feu);
        Install(routines.deliverFramePlaneAddress, 0x0080f460u);
        Install(routines.addLumaNoise, 0x0081271fu);
        return;
    }

    if (first != 0) {
        ::nfs::Named<SpreadFn>(&::nfs::video::SpreadWordTable_8129be)();
        Install(routines.filterVerticalTableEdge, 0x00814596u);
        Install(routines.filterHorizontalTableEdge, 0x008147bdu);
        Install(routines.responseTable, 0x0081455fu);
        Install(routines.filterLimitAddress, 0x00808f07u);
        Install(routines.copyFilteredBlock, 0x00810107u);
        Install(routines.smoothWeightedBlock, 0x0080f6e2u);
        Install(routines.filterBandLow, 0x00808f3eu);
        Install(routines.filterBandHigh, 0x0080a1e5u);
        Install(routines.filterPredictionBand, 0x0080b6beu);
        Install(routines.filterVerticalLoopEdge, 0x00813b0fu);
        Install(routines.filterHorizontalLoopEdge, 0x00813db1u);
        Install(routines.scaleRow1To2, 0x00813a4eu);
        Install(routines.scaleRow3To5, 0x0081330eu);
        Install(routines.scaleRow4To5, 0x008133d8u);
        Install(routines.fillMiddleRow1To2, 0x008139d9u);
        Install(routines.copyLastRow1To2, 0x00813a2fu);
        Install(routines.fillInnerRows3To5, 0x00813746u);
        Install(routines.fillLastRow3To5, 0x008138b4u);
        Install(routines.fillInnerRows4To5, 0x008134c0u);
        Install(routines.fillLastRow4To5, 0x00813626u);
        Install(routines.filterVerticalEdge8, 0x008129f2u);
        Install(routines.filterHorizontalEdge8, 0x00812c5fu);
        Install(routines.filterHorizontalPrediction, 0x00812dbfu);
        Install(routines.filterVerticalPrediction, 0x0081312du);
        Install(routines.combineLuma, 0x0080f601u);
        Install(routines.deliverFramePlaneAddress, 0x0080f536u);
        Install(routines.addLumaNoise, 0x0080c664u);
        return;
    }

    Install(routines.filterVerticalTableEdge, 0x00803ed8u);
    Install(routines.filterHorizontalTableEdge, 0x00803f29u);
    Install(routines.responseTable, 0x00803e34u);
    Install(routines.filterLimitAddress, 0x00801ca1u);
    Install(routines.copyFilteredBlock, 0x008052e5u);
    Install(routines.smoothWeightedBlock, &Vp6FrameFilters::SmoothWeightedBlock);
    Install(routines.filterBandLow, &Vp6FrameFilters::FilterBandLow);
    Install(routines.filterBandHigh, &Vp6FrameFilters::FilterBandHigh);
    Install(routines.filterPredictionBand, &Vp6FrameFilters::FilterPredictionBand);
    Install(routines.filterVerticalLoopEdge, 0x008062e7u);
    Install(routines.filterHorizontalLoopEdge, 0x0080639au);
    Install(routines.scaleRow1To2, 0x007fef19u);
    Install(routines.fillMiddleRow1To2, 0x007fef4fu);
    Install(routines.copyLastRow1To2, 0x007fef7fu);
    Install(routines.scaleRow3To5, 0x007fec00u);
    Install(routines.fillInnerRows3To5, 0x007fecfeu);
    Install(routines.fillLastRow3To5, 0x007fedaau);
    Install(routines.scaleRow4To5, 0x007fe913u);
    Install(routines.fillInnerRows4To5, 0x007fe9fdu);
    Install(routines.fillLastRow4To5, 0x007feaa0u);
    Install(routines.filterVerticalEdge8, 0x00803f91u);
    Install(routines.filterHorizontalEdge8, 0x00803ffcu);
    Install(routines.filterHorizontalPrediction, 0x0080407bu);
    Install(routines.filterVerticalPrediction, 0x008040e6u);
    Install(routines.combineLuma, 0x00808e5bu);
    Install(routines.deliverFramePlaneAddress, 0x00808daeu);
    Install(routines.addLumaNoise, 0x007fcaeau);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00801939, nfs::video::PublishDecoderRoutines_801939);
NFS_DIAGNOSTIC_CODE(0x00801939, nfs::video::PublishDecoderRoutines_801939);
