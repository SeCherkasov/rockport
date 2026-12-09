#include "game/lua/values/attribute_value_projection.h"
#include "core/hook.h"

namespace nfs::lua {

// These entries keep the dispatcher-owned request separately while the native
// first argument is replaced by the extended integer read from the attribute.
#define NFS_ATTRIBUTE_SMALL_ENTRY(method, selector) \
    __attribute__((naked, noipa)) \
    void AttributeValueProjection::method(AttributeValueRequest*) { \
        __asm__ volatile( \
            "movl 4(%%esp), %%eax\n\tleal 4(%%esp), %%edx\n\t" \
            "pushl %[kind]\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "call %P[run]\n\taddl $12, %%esp\n\t" \
            ".cfi_adjust_cfa_offset -12\n\tret" \
            : : [kind] "i"(SmallInteger::selector), \
                [run] "i"(&AttributeValueProjection::PushSmallIncoming) : "memory"); \
    }
NFS_ATTRIBUTE_SMALL_ENTRY(PushInt16, Int16)
NFS_ATTRIBUTE_SMALL_ENTRY(PushInt8, Int8)
NFS_ATTRIBUTE_SMALL_ENTRY(PushUInt16, UInt16)
NFS_ATTRIBUTE_SMALL_ENTRY(PushUInt8, UInt8)
#undef NFS_ATTRIBUTE_SMALL_ENTRY

__attribute__((naked, noipa))
void AttributeValueProjection::PushUInt32(AttributeValueRequest*) {
    __asm__ volatile(
        "movl 4(%%esp), %%eax\n\tleal 4(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\taddl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        : : [run] "i"(&AttributeValueProjection::PushUnsignedIncoming) : "memory");
}

} // namespace nfs::lua

#define NFS_ATTRIBUTE_BIND(address, method) \
    NFS_BIND_CODE(address, nfs::lua::AttributeValueProjection::method); \
    NFS_DIAGNOSTIC_CODE(address, nfs::lua::AttributeValueProjection::method);
NFS_ATTRIBUTE_BIND(0x0060a1f0, PushFloat)
NFS_ATTRIBUTE_BIND(0x0060a240, PushDouble)
NFS_ATTRIBUTE_BIND(0x0060a290, PushInt64)
NFS_ATTRIBUTE_BIND(0x0060a2e0, PushInt32)
NFS_ATTRIBUTE_BIND(0x0060a330, PushInt16)
NFS_ATTRIBUTE_BIND(0x0060a380, PushInt8)
NFS_ATTRIBUTE_BIND(0x0060a450, PushUInt32)
NFS_ATTRIBUTE_BIND(0x0060a4b0, PushUInt16)
NFS_ATTRIBUTE_BIND(0x0060a500, PushUInt8)
NFS_ATTRIBUTE_BIND(0x0060a550, PushBoolean)
#undef NFS_ATTRIBUTE_BIND
