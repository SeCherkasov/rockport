#include "game/input/bindings/action_binding_runtime.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* AcquireSharedRecord_634370();
void* NFS_THISCALL RecordAt_628cb0(void*, unsigned);
}
namespace nfs::init {
unsigned NFS_THISCALL NameHash_634da0(void*, int);
}

namespace nfs::input {
void NFS_THISCALL ApplyDefaultPadBindings(void*);

namespace {
constexpr unsigned kProfileActions = 19;
constexpr unsigned kBindingBytes = ActionBindingTable::kProfileBindingBytes;
static_assert(kBindingBytes == 0x30);
static_assert(sizeof(ActionBinding) - offsetof(ActionBinding, keyboard) == kBindingBytes);

using Word __attribute__((may_alias, aligned(1))) = unsigned;

volatile Word& WordAt(unsigned cursor) {
    return *reinterpret_cast<volatile Word*>(cursor);
}

void* AcquireProfileContext() {
    auto* const module = static_cast<unsigned char*>(frontend::AcquireSharedRecord_634370());
    return *reinterpret_cast<void* const volatile*>(module + 8);
}
}  // namespace

unsigned NFS_THISCALL ActionBindingTable::ProfileBindingBytes(const void*) {
    return kProfileBindingBytes;
}

unsigned char* ActionBindingTable::WriteProfile(unsigned char* first, unsigned char* limit) {
    void* const context = AcquireProfileContext();
    const unsigned hash = init::NameHash_634da0(context, 3);
    unsigned cursor = reinterpret_cast<unsigned>(first);
    const unsigned end = reinterpret_cast<unsigned>(limit);
    if (cursor + 4u <= end) {
        WordAt(cursor) = hash;
        cursor += 4;
    }

    for (unsigned action = 0; action < kProfileActions; ++action) {
        const void* const payload = frontend::RecordAt_628cb0(context, action);
        const unsigned next = cursor + kBindingBytes;
        if (next <= end) {
            CopyBlock(reinterpret_cast<void*>(cursor), payload, kBindingBytes);
            cursor = next;
        }
    }
    return reinterpret_cast<unsigned char*>(cursor);
}

unsigned char* ActionBindingTable::ReadProfile(unsigned char* first, unsigned char* limit) {
    void* const context = AcquireProfileContext();
    const unsigned begin = reinterpret_cast<unsigned>(first);
    const unsigned end = reinterpret_cast<unsigned>(limit);
    unsigned cursor = begin + 4u;
    // At the only native call site (5ACD30), the end also seeded ECX. The
    // saved hash retains that value if the four-byte read is refused.
    const unsigned savedHash = cursor <= end ? WordAt(begin) : end;

    for (unsigned action = 0; action < kProfileActions; ++action) {
        void* const payload = frontend::RecordAt_628cb0(context, action);
        const unsigned next = cursor + kBindingBytes;
        if (next <= end) CopyBlock(payload, reinterpret_cast<const void*>(cursor), kBindingBytes);
        cursor = next;
    }

    const unsigned currentHash = init::NameHash_634da0(context, 3);
    if (savedHash != currentHash && currentHash != 0) ApplyDefaultPadBindings(context);
    return reinterpret_cast<unsigned char*>(cursor);
}
}  // namespace nfs::input

NFS_BIND_CODE(0x00628cc0, nfs::input::ActionBindingTable::ProfileBindingBytes);
NFS_DIAGNOSTIC_CODE(0x00628cc0, nfs::input::ActionBindingTable::ProfileBindingBytes);
