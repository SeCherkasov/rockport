#include "game/render/postprocess/accumulation_buffer.h"
#include "core/original_data/copy.h"
#if defined(__x86_64__)
namespace nfs::copy {
NFS_COPY_BSS(0x009A3ABC)
unsigned NFS_COPY_NAME(bss_009A3ABC)=0;
NFS_COPY_DATA(0x008F9218)
unsigned NFS_COPY_NAME(data_008F9218)=1;
}
namespace nfs::render {
void AccumulationBuffer::RequestFlush(){copy::bss_009A3ABC=1;}
void AccumulationBuffer::CompleteFlush(){copy::bss_009A3ABC=0;}
unsigned AccumulationBuffer::PendingFlush(){return copy::bss_009A3ABC;}
}
#endif
