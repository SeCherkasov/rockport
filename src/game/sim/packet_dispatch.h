#pragma once

namespace nfs::sim {

// Borrowed dispatch prefix of the packets sent to simulation services. Each
// derived request supplies its own payload; the base only owns this table word.
struct PacketDispatch {
    unsigned table;

    static void RestoreBaseTable(volatile unsigned& table);
};

}  // namespace nfs::sim
