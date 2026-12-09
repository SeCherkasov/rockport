#pragma once

#include <cstddef>

namespace nfs::car {

// RenderConn::Pkt_Heli_Open, as its methods read it. Offsets are from the
// bodies at 0x0068C690; the size is not known (no constructor read).
struct RenderConn_Pkt_Heli_Open {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned char field_c;
};
static_assert(offsetof(RenderConn_Pkt_Heli_Open, field_0) == 0x0);
static_assert(offsetof(RenderConn_Pkt_Heli_Open, field_4) == 0x4);
static_assert(offsetof(RenderConn_Pkt_Heli_Open, field_8) == 0x8);
static_assert(offsetof(RenderConn_Pkt_Heli_Open, field_c) == 0xc);

}  // namespace nfs::car
