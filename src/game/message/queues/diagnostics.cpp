#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/message/original_data/objects.h"
namespace nfs::str { int Format(char* destination, const char* format, ...); }
namespace nfs::message {
int ActionQueue::FormatStatus() const {
    char line[0x80];
    return str::Format(line, reinterpret_cast<const char*>(NFS_AT(rdata_008A79F4)),
        *reinterpret_cast<unsigned*>(NFS_AT(bss_00925968)),
        static_cast<unsigned>(port), identifier, static_cast<const char*>(label));
}
int NFS_THISCALL FormatActionQueue_626d90(void* self) {
    return static_cast<ActionQueue*>(self)->FormatStatus();
}
}
NFS_BIND_CODE(0x00626d90, nfs::message::FormatActionQueue_626d90);
NFS_DIAGNOSTIC_CODE(0x00626d90, nfs::message::FormatActionQueue_626d90);
