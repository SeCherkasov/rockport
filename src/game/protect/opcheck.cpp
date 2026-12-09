#include "core/hook.h"
#include "core/original.h"
#include "game/protect/add_node.h"

// The checker every protected operator of protect/ops.cpp calls after its
// arithmetic (`CodeAt<CheckFn>(0x005ac310)` there).
// Belongs next to protect/ops.cpp.

namespace nfs::protect {

// 0x005ABE00, 0x005ABF80, 0x005ABFE0, 0x005AC150, 0x005AC230
// (protect/grownodetable.cpp): thiscall on a scratch byte, one word, `ret 4`.
using Node5ac310Fn = void NFS_THISCALL(unsigned char* scratch, unsigned item);

// 0x005AC310, 238 bytes. Answers `value`. With `code` 0x16 the operand
// `left` picks, through the jump table at 0x005AC3FE, one of five node
// routines run on a zeroed frame byte with `right`: 2 -> 0x005ABE00,
// 3 -> 0x005ABF80, 4 -> 0x005ABFE0, 5 -> 0x005AC150, 6 -> 0x005AC230;
// anything else, or another code, does nothing. The two marker runs
// around the body (`push eax; mov eax,0xCFCECDCC; ... pop eax`) leave
// every register as it was and are not reproduced. `kind` is not read.
// cdecl, five words, bare `ret`.
unsigned Check_5ac310([[maybe_unused]] unsigned kind, unsigned code,
                      unsigned left, unsigned right, unsigned value) {
    if (code == 0x16u) {
        unsigned char scratch = 0;
        switch (left) {
        case 2:
            ::nfs::CodeAt<Node5ac310Fn>(0x005abe00u)(&scratch, right);
            break;
        case 3:
            AddNode(&scratch, right);
            break;
        case 4:
            ::nfs::CodeAt<Node5ac310Fn>(0x005abfe0u)(&scratch, right);
            break;
        case 5:
            ::nfs::CodeAt<Node5ac310Fn>(0x005ac150u)(&scratch, right);
            break;
        case 6:
            ::nfs::CodeAt<Node5ac310Fn>(0x005ac230u)(&scratch, right);
            break;
        default:
            break;
        }
    }
    return value;
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x005AC310, nfs::protect::Check_5ac310);
NFS_DIAGNOSTIC_CODE(0x005AC310, nfs::protect::Check_5ac310);
