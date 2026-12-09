#include "game/world/legacy/palette_quantizer_state.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/world/original_data/objects.h"

// `altersingle` of the colour quantiser in zWorld.obj: pull one entry of
// the network towards a pixel. Belongs next to world/neuquant.cpp, whose
// Learn_73c260 calls the ordinary body directly; the registered entry
// retains the original EAX/EDX/EDI and three-stack-word contract.

namespace nfs::world {
namespace {

// One channel: the value less weight times its distance from the pixel's,
// over 1024 with the truncating signed division (`cdq; and edx,0x3FF;
// add; sar 10`). The product wraps as `imul` does.
inline int Pull(int value, int wanted, int weight) {
    const int product = static_cast<int>(
        static_cast<unsigned>(value - wanted) * static_cast<unsigned>(weight));
    return value - product / 1024;
}

}  // namespace

// 0x0073C020, 142 bytes. The entry number arrives in eax, the first
// channel in edx and the weight in edi; the other three channels are the
// stack words. The entry is the four words at 0x009AF388 + entry * 20,
// each pulled towards its channel in order. cdecl, bare `ret`.
void AlterSingleBody_73c020(int entry, int first, int weight, int second,
                            int third, int fourth) {
    int* const network = ::nfs::OpaqueAt<int>(::nfs::world::PaletteQuantizerState::Address());
    int* const cell = network + entry * 5;
    cell[0] = Pull(cell[0], first, weight);
    cell[1] = Pull(cell[1], second, weight);
    cell[2] = Pull(cell[2], third, weight);
    cell[3] = Pull(cell[3], fourth, weight);
}

NFS_TAKE_EAX_EDX_EDI_CDECL_R(3, void, AlterSingle_73c020,
                             ([[maybe_unused]] int second,
                              [[maybe_unused]] int third,
                              [[maybe_unused]] int fourth),
                             AlterSingleBody_73c020)

}  // namespace nfs::world

NFS_BIND_CODE(0x0073c020, nfs::world::AlterSingle_73c020);
NFS_DIAGNOSTIC_CODE(0x0073c020, nfs::world::AlterSingle_73c020);
