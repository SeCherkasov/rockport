#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
}  // namespace nfs::frontend



// 0x00588420 and two copies at 0x005889F0 and 0x00588B40. The three are the
// same function three times over: the only number that differs between them is
// the target of the one forward branch, and a branch target is relative by
// construction. Everything else -- every offset, every slot, every call --
// matches instruction for instruction.
//
// What it does: it fills a record from the owner, links the record into the
// owner's circular list, adds one more step to a running total, and then asks
// the record four questions through its own vtable before measuring two
// distances. The answer is the number of steps taken before this one.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// A node of the circular list: next first, then prev. The head is a node of
// the owner itself, at +0x2C.
struct Link {
    Link* next;
    Link* prev;
};

// All four are still the game's.
using MakeFn = void* NFS_THISCALL(void* self, void* key);
using HookFn = void NFS_THISCALL(void* self);
using PairOutFn = void(void* source, float* first, float* second);

}  // namespace

unsigned NFS_THISCALL AttachSample(void* self, void* record) {
    At<void*>(record, 0x2c) =
        ::nfs::CodeAt<MakeFn>(0x00573cc0u)(self, At<void*>(self, 0xb0));
    At<void*>(record, 0x30) =
        ::nfs::CodeAt<MakeFn>(0x00573cc0u)(self, At<void*>(self, 0xb4));
    At<void*>(record, 0x24) =
        ::nfs::CodeAt<MakeFn>(0x00573d80u)(self, At<void*>(self, 0xbc));

    ::nfs::StoreWord(record, 0x0c, At<unsigned>(self, 0xd4));
    At<unsigned>(record, 0x10) = At<unsigned>(self, 0xd8);
    At<unsigned>(record, 0x34) = At<unsigned>(self, 0xe4);
    At<unsigned>(record, 0x38) = At<unsigned>(self, 0xe8);
    At<unsigned>(record, 0x3c) = At<unsigned>(self, 0xec);
    At<unsigned>(record, 0x40) = At<unsigned>(self, 0xf0);
    At<unsigned>(record, 0x44) = At<unsigned>(self, 0xf4);
    At<unsigned>(record, 0x48) = At<unsigned>(self, 0xf8);

    // Push the record on the back of the list.
    Link* const head = &At<Link>(self, 0x2c);
    Link* const back = head->prev;
    Link* const node = &At<Link>(record, 0x4);
    back->next = node;
    head->prev = node;
    node->next = head;
    node->prev = back;

    const float total = At<float>(self, 0x100) + At<float>(self, 0xe0) +
                        At<float>(self, 0xd8);
    At<unsigned>(self, 0x104) = At<unsigned>(self, 0x104) + 1u;
    At<float>(self, 0xd8) = total;
    At<float>(self, 0xf8) = total;

    // The vtable is read again before every call, because a hook is free to
    // change it -- that is what the original does, and the reason is its own.
    if (At<unsigned char>(record, 0x28) == 0u) {
        reinterpret_cast<HookFn*>(At<void**>(record, 0x0)[8])(record);
    }
    reinterpret_cast<HookFn*>(At<void**>(record, 0x0)[5])(record);
    reinterpret_cast<HookFn*>(At<void**>(record, 0x0)[3])(record);
    reinterpret_cast<HookFn*>(At<void**>(record, 0x0)[4])(record);

    // Three answers on the stack, left uninitialised exactly as the original
    // leaves them: every one of them is written by the call that reads it.
    float first;
    float second;
    float scratch;
    ::nfs::Named<PairOutFn>(&::nfs::frontend::ElementOrigin_514fd0)(At<void*>(record, 0x30), &first, &scratch);
    ::nfs::Named<PairOutFn>(&::nfs::frontend::ElementExtent_515520)(At<void*>(record, 0x30), &scratch, &second);
    At<float>(record, 0x14) = __builtin_fabsf(
        At<float>(record, 0x0c) - (__builtin_fabsf(scratch) + first));

    ::nfs::Named<PairOutFn>(&::nfs::frontend::ElementExtent_515520)(At<void*>(record, 0x30), &second, &scratch);
    At<float>(record, 0x18) = __builtin_fabsf(scratch);

    return At<unsigned>(self, 0x104) - 1u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00588420, nfs::frontend::AttachSample);
NFS_DIAGNOSTIC_CODE(0x00588420, nfs::frontend::AttachSample);
NFS_BIND_CODE(0x005889f0, nfs::frontend::AttachSample);
NFS_DIAGNOSTIC_CODE(0x005889f0, nfs::frontend::AttachSample);
NFS_BIND_CODE(0x00588b40, nfs::frontend::AttachSample);
NFS_DIAGNOSTIC_CODE(0x00588b40, nfs::frontend::AttachSample);
