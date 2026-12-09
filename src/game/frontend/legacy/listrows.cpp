#include "game/frontend/career/infraction_counters.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/arrayscroller.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::sweep22 {
int NFS_THISCALL FEPlayerCarDB_ForAllCareerRecordsSum(void* self, void* visitor);
}  // namespace nfs::sweep22



// Two bodies around a screen's list of rows.
//
//   0x00582C70  hand every row of the list to the renderer at 0x009195E0
//   0x005903B0  how many entries one mask stands for, counted two ways
//
// 0x005903B0 opens a structured exception frame whose FuncInfo at 0x008D489C
// carries nTryBlocks zero: it is there to take the visitor apart again if the
// call below it throws, and this module is built `-fno-exceptions`. The frame
// is not reproduced, the same reading as the one in `attrib/create.cpp`.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00582C70 -- this in ecx, no stack arguments, bare `ret`.
//
// The list at +0x18 is circular and its head is the field itself, so the walk
// ends where it started. Each row is drawn with the style at +0xB0 when it has
// one and the screen's own at +0x14 when it does not, and bit two of the byte
// at +0xA0 says whether the row also carries the extra at +0xB4 -- with it the
// four-argument entry point is taken, without it the three-argument one.
void NFS_THISCALL PublishRows_582c70(void* self) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x006be6d0u)(
        render::SceneViewRegistry::Data(), At<void*>(self, 0x20));

    void* const head = static_cast<unsigned char*>(self) + 0x18;
    void* row = At<void*>(self, 0x18);
    while (row != head) {
        void* style = At<void*>(row, 0xb0);
        if (style == nullptr) {
            style = At<void*>(self, 0x14);
        }
        void* const body = static_cast<unsigned char*>(row) + 0x10;
        if ((At<unsigned char>(row, 0xa0) & 4u) != 0u) {
            ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*, void*, void*)>(
                0x006be720u)(render::SceneViewRegistry::Data(), body, style, At<void*>(row, 0xb4),
                             nullptr);
        } else {
            ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*, void*)>(
                0x006be700u)(render::SceneViewRegistry::Data(), body, style, nullptr);
        }
        row = At<void*>(row, 0x0);
    }

    At<unsigned>(self, 0x10) += 1u;
    At<unsigned>(self, 0xc) |= 2u;
}

// 0x005903B0 -- this in ecx, two words on the stack, `ret 0x8`.
//
// Two counts added together. The first comes out of one of two banks the
// screen keeps, at +0x8CA8 and +0x8CB8, and the flag picks which; 0x0056F510
// answers a word and leaves the upper half of eax as it found it, but every
// mask this is called with lands on its jump table, and every arm of that
// table reaches eax through a `movzx` of a byte -- so the upper half is zero
// on every path taken, and a widened word is the same number.
//
// The second is a walk over the screen's own slots, driven by a twelve-byte
// visitor built on the stack: the table at 0x008A1140, the mask, and the flag.
int NFS_THISCALL TotalForMask_5903b0(void* self, unsigned mask,
                                     unsigned char second) {
    void* const bank = static_cast<unsigned char*>(self) +
                       (second != 0u ? 0x8ca8u : 0x8cb8u);
    const unsigned counted =
        ::nfs::frontend::FEInfractionsData::CounterForMask(
            static_cast<const FEInfractionsData*>(bank), mask);

    struct Visitor {
        unsigned table;
        unsigned mask;
        unsigned char flag;
    };
    Visitor visitor;
    visitor.table = NFS_AT(rdata_008A111C, 0x24);
    visitor.mask = mask;
    visitor.flag = second;

    const int summed =
        ::nfs::Named<int NFS_THISCALL(void*, void*)>(&::nfs::sweep22::FEPlayerCarDB_ForAllCareerRecordsSum)(self,
                                                                   &visitor);
    return summed + static_cast<int>(counted);
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x00582c70, nfs::frontend::PublishRows_582c70);
NFS_DIAGNOSTIC_CODE(0x00582c70, nfs::frontend::PublishRows_582c70);
NFS_BIND_CODE(0x005903b0, nfs::frontend::TotalForMask_5903b0);
NFS_DIAGNOSTIC_CODE(0x005903b0, nfs::frontend::TotalForMask_5903b0);
