#pragma once

namespace nfs::copy {extern unsigned data_008F9218 __asm__("data_008F9218");}
namespace nfs::render {

class AccumulationBuffer {
public:
    static void RequestFlush();
    static void CompleteFlush();
    static unsigned PendingFlush();
};

}  // namespace nfs::render
