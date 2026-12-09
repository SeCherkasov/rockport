#pragma once

namespace nfs::audio {
// A compiled-event instance borrows a record, its allocation base and an
// owner. Destroy detaches its subscriptions before returning that allocation.
class CompiledEventRecord final {
public:
    static int Destroy(void* handle) __attribute__((naked, noipa));
private:
    static unsigned long long DestroyContents(unsigned handle, unsigned firstRecord)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
