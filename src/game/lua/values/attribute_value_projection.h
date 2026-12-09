#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::attrib { struct EntryCursor; }

namespace nfs::lua {

// The attribute dispatcher owns this record and its cursor. The state is read
// after resolving and loading the attribute, since resolution may call out.
struct __attribute__((may_alias)) AttributeValueRequest {
    ValueStack* volatile state;
    unsigned unk_04;
    attrib::EntryCursor* volatile cursor;
    int volatile index;
};
static_assert(sizeof(AttributeValueRequest) == 0x10);
static_assert(offsetof(AttributeValueRequest, cursor) == 8);
static_assert(offsetof(AttributeValueRequest, index) == 0xc);

class AttributeValueProjection final {
public:
    static void PushFloat(AttributeValueRequest* request);
    static void PushDouble(AttributeValueRequest* request);
    static void PushInt64(AttributeValueRequest* request);
    static void PushInt32(AttributeValueRequest* request);
    static void PushInt16(AttributeValueRequest* request);
    static void PushInt8(AttributeValueRequest* request);
    static void PushUInt32(AttributeValueRequest* request);
    static void PushUInt16(AttributeValueRequest* request);
    static void PushUInt8(AttributeValueRequest* request);
    static void PushBoolean(AttributeValueRequest* request);

private:
    enum class SmallInteger : unsigned { Int16, Int8, UInt16, UInt8 };
    static const void* Resolve(AttributeValueRequest* request, unsigned bytes);
    static void PushSmallIncoming(AttributeValueRequest* request,
                                  volatile unsigned* incoming,
                                  SmallInteger kind);
    static void PushUnsignedIncoming(AttributeValueRequest* request,
                                     volatile unsigned* incoming);
};

} // namespace nfs::lua
