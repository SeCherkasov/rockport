#include "game/lua/tables/raw_table_operations.h"
#include "core/hook.h"

namespace nfs::lua {
// Incoming words remain in the caller's frame; each C++ stage holds only the
// values captured before callbacks and reads later argument words explicitly.
#define NFS_RAW_FRONT(result, method, parameters, incoming) \
    result __attribute__((naked, noipa)) RawTableOperations::method parameters { \
        __asm__ volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t" \
            ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\taddl $4, %%esp\n\t" \
            ".cfi_adjust_cfa_offset -4\n\tret" \
            : : [run] "i"(&RawTableOperations::incoming) : "memory"); \
    }
NFS_RAW_FRONT(Value*, FindOrInsert, (ValueStack*, TableStorage*, const Value*), FindOrInsertIncoming)
NFS_RAW_FRONT(unsigned, ReplaceTop, (ValueStack*, int), ReplaceTopIncoming)
NFS_RAW_FRONT(Value*, PushInteger, (ValueStack*, int, int), PushIntegerIncoming)
NFS_RAW_FRONT(Value*, SetTopPair, (ValueStack*, int), SetTopPairIncoming)
NFS_RAW_FRONT(Value*, SetInteger, (ValueStack*, int, int), SetIntegerIncoming)
NFS_RAW_FRONT(void, MoveFirstToIntegerKey, (ValueStack*, int, int), MoveFirstToIntegerKeyIncoming)
NFS_RAW_FRONT(unsigned, PushRegistry, (ValueStack*, const char*), PushRegistryIncoming)
#undef NFS_RAW_FRONT
} // namespace nfs::lua

#define NFS_RAW_BIND(address, method) \
    NFS_BIND_CODE(address, nfs::lua::RawTableOperations::method); \
    NFS_DIAGNOSTIC_CODE(address, nfs::lua::RawTableOperations::method);
NFS_RAW_BIND(0x00607de0, FindOrInsert)
NFS_RAW_BIND(0x0060b0b0, ReplaceTop)
NFS_RAW_BIND(0x0060b0f0, PushInteger)
NFS_RAW_BIND(0x0060b140, SetTopPair)
NFS_RAW_BIND(0x0060e3b0, SetInteger)
NFS_RAW_BIND(0x00615a60, PushRegistry)
NFS_RAW_BIND(0x0060fc50, MoveFirstToIntegerKey)
#undef NFS_RAW_BIND
