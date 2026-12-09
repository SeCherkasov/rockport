#pragma once

#include <cstddef>

namespace nfs::attrib { struct EntryCursor; }
namespace nfs::lua {
struct ValueStack;

// Borrowed attribute-publication packet; the word at +4 is unread here.
struct __attribute__((may_alias)) AttributeStringRequest {
    ValueStack* volatile state;
    unsigned unk_04;
    attrib::EntryCursor* volatile cursor;
    unsigned volatile index;
};
static_assert(offsetof(AttributeStringRequest, cursor) == 8);
static_assert(offsetof(AttributeStringRequest, index) == 12);
static_assert(sizeof(AttributeStringRequest) == 16);

class AttributeStringPublication {
public:
    // Returns the physical unspecified EAX left by the accepted void push.
    static unsigned Push(AttributeStringRequest* request);
    static unsigned PushTextField(AttributeStringRequest* request);
};
}  // namespace nfs::lua
