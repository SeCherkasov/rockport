#include "game/car/render/car_skin_quantization_storage.h"
#include "game/world/legacy/palette_quantizer_state.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep41 {
int contest(int first, int second, int third, int fourth);
}  // namespace nfs::sweep41
namespace nfs::world {
constinit int PaletteQuantizerState::rows_[kRows * kWordsPerRow]{};
constinit int PaletteQuantizerState::count_ = kRows;
constinit unsigned PaletteQuantizerState::debt_[kRows]{};
constinit unsigned PaletteQuantizerState::credit_[kRows]{};

void AlterSingleBody_73c020(int entry, int first, int weight, int second,
                            int third, int fourth);
void NFS_REGPARM3 SpreadRowChannels_73c0b0(int centre, int, int reach, int first, int second, int third, int fourth);
}  // namespace nfs::world



// Learn, zWorld.obj.

// 0x0073C260 -- `learn`, the training pass of the colour quantiser whose two
// halves are already here: 0x0073BF20 (`contest`, world/worldhelpers2.cpp)
// picks the entry closest to a pixel, and 0x0073C0B0 (SpreadRowChannels_73c0b0,
// world/spreadrowchannels.cpp) drags that entry's neighbours after it. This
// body is the loop around the pair.
//
// Four channels, not three: the original reads [ecx], [ecx+1], [ecx+2] and
// [ecx+3] at 0x0073C390 and shifts each one left by four, so the picture is
// four bytes to the pixel and the step below is four times a prime.
//
// The numbers the body names, all of them read off the image rather than
// guessed: the network is 0x009AF388 with a stride of twenty bytes, its size
// is the word at 0x00904A10, the weights it hands the neighbour pass live at
// 0x009AE8B0, the picture pointer at 0x009B0788, its length at 0x009AF284,
// the sampling factor at 0x009AF280, and the divisor the step of alpha uses
// at 0x009AF27C -- which this body itself writes, first thing.
//
// Two divisions are written as the original's constants rather than as the
// shifts GCC would pick: the radius falls by a thirtieth each cycle
// (0x0073C445, the magic 0x77777777 with `sar edx,4`), and a cycle is a
// hundredth of the sample (0x0073C2B0, the magic 0x51EB851F with `sar edx,5`).
//
// The step of the walk is four times the first of 499, 491 and 487 that does
// not divide the length, and four times 503 when all three do. The original
// spells the last two branchlessly -- `neg edx; sbb edx,edx; and edx,-64; add
// edx,0x7DC` at 0x0073C35E -- which is 2012 for a length 487 divides and 1948
// for one it does not; both are the same pair of cases written out below.
//
// Nothing here touches the register stack, so none of the rounding that the
// rest of the tree spends its care on applies: every value in this body is an
// int, and every division is the truncating one C++ already has.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0073BF20 -- contest, ours since world/worldhelpers2.cpp. Four channels in,
// the number of the entry that won. Called by address, as the original does.
using ContestFn = int(int first, int second, int third, int fourth);

// 0x0073C0B0 -- SpreadRowChannels_73c0b0, ours since
// world/spreadrowchannels.cpp. The centre entry rides in eax and the reach in
// ecx, with edx unused between them; that is regparm(3), and the four channels
// go on the stack.
using SpreadFn = void NFS_REGPARM3(int centre, int, int reach, int first,
                                   int second, int third, int fourth);

constexpr auto kNetworkSize = [] { return ::nfs::world::PaletteQuantizerState::CountAddress(); };
constexpr auto kAlphaDivisor = NFS_DATA_LOCATION(bss_009AF27C);
constexpr auto kSampleFactor = NFS_DATA_LOCATION(bss_009AF280);
constexpr auto kPictureLength = NFS_DATA_LOCATION(bss_009AF284);
constexpr auto kPicture = NFS_DATA_LOCATION(bss_009B0788);
constexpr auto kWeights = NFS_DATA_LOCATION(carSkinQuantizationStorage);

// The known Learn edge passes all six values to the ordinary body.
// The physical 0x0073C020 register entry remains in neuquantalter.cpp.
using AlterFn = decltype(::nfs::world::AlterSingleBody_73c020);

// The weights the neighbour pass reads, one per step of the reach. The table
// is walked with a scaled index, so its address is held behind a barrier:
// folded into a literal per unrolled step it would put addresses in our code
// that the original never names.
inline void PublishWeights(int reach, int weight) {
    int* const weights = ::nfs::OpaqueAt<int>(NFS_LOCATION_ADDRESS(kWeights));
    const int span = reach * reach;
    for (int index = 0; index < reach; ++index) {
        weights[index] = weight * (((span - index * index) << 8) / span);
    }
}

}  // namespace

void Learn_73c260() {
    const int length = Global<int>(NFS_LOCATION_ADDRESS(kPictureLength));
    const int factor = Global<int>(NFS_LOCATION_ADDRESS(kSampleFactor));
    Global<int>(NFS_LOCATION_ADDRESS(kAlphaDivisor)) = (factor - 1) / 3 + 30;

    unsigned char* place = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kPicture));
    unsigned char* const end = place + length;
    const int pixels = length / (factor * 4);

    int cycle;
    if (pixels > 100) {
        cycle = pixels / 100;
    } else {
        cycle = 1;
    }

    int weight = 0x400;
    int radius = (Global<int>(NFS_LOCATION_ADDRESS(kNetworkSize)) >> 3) << 6;
    int reach = radius >> 6;
    if (reach <= 1) {
        reach = 0;
    }
    PublishWeights(reach, weight);

    // The original divides for real: 0x0073C327, 0x0073C33F and
    // 0x0073C357 each load the divisor into edi and run idiv.  Written
    // plainly, GCC replaces every one of them with a multiply by a magic
    // constant, and the add/cmp operands of that idiom (0x0041AAD6,
    // 0x0042BCBD, 0x00434911, 0x008355AC, 0x0085797A, 0x00869223) land
    // inside the image, where make consts reads them as addresses the
    // original never mentions.  The barrier on the divisor restores the
    // shape the original executes.
    int step;
    if (length % ::nfs::Opaque(499) != 0) {
        step = 4 * 499;
    } else if (length % ::nfs::Opaque(491) != 0) {
        step = 4 * 491;
    } else if (length % ::nfs::Opaque(487) != 0) {
        step = 4 * 487;
    } else {
        step = 4 * 503;
    }

    if (pixels <= 0) {
        return;
    }

    int seen = 0;
    do {
        const int first = place[0] << 4;
        const int second = place[1] << 4;
        const int third = place[2] << 4;
        const int fourth = place[3] << 4;

        const int centre = ::nfs::Named<ContestFn>(&::nfs::sweep41::contest)(
            first, second, third, fourth);

        ::nfs::Named<AlterFn>(&::nfs::world::AlterSingleBody_73c020)(
            centre, first, weight, second, third, fourth);

        if (reach != 0) {
            ::nfs::Named<SpreadFn>(&::nfs::world::SpreadRowChannels_73c0b0)(centre, 0, reach, first,
                                                 second, third, fourth);
        }

        place += step;
        while (place >= end) {
            place -= length;
        }

        ++seen;
        if (seen % cycle == 0) {
            weight -= weight / Global<int>(NFS_LOCATION_ADDRESS(kAlphaDivisor));
            radius -= radius / 30;
            reach = radius >> 6;
            if (reach <= 1) {
                reach = 0;
            }
            PublishWeights(reach, weight);
        }
    } while (seen < pixels);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073c260, nfs::world::Learn_73c260);
NFS_DIAGNOSTIC_CODE(0x0073c260, nfs::world::Learn_73c260);
