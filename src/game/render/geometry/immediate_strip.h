#pragma once
#include "core/original.h"

namespace nfs::render {

// Owns the current immediate-geometry record, counters and working transform.
// The count word remains part of the native packet but is not read by Begin.
class ImmediateStrip final {
public:
    static unsigned __attribute__((naked, noipa)) Begin(
        void* owner, unsigned count, const void* matrix);
    static unsigned __attribute__((naked, noipa)) BeginRelay(
        void* owner, unsigned count, const void* matrix);
    static void* WorkingTransform() { return TransformWords(); }

private:
    struct __attribute__((may_alias)) TransformWord { volatile unsigned bits; };
    static_assert(sizeof(TransformWord) == 4);
    struct alignas(16) TransformStorage { TransformWord words[16]; };
    static_assert(sizeof(TransformStorage) == 0x40);
    static TransformStorage transform_;
    static TransformWord* TransformWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return transform_.words;
#else
        return reinterpret_cast<TransformWord*>(0x00986ED0u);
#endif
    }
    struct Arguments;
    static unsigned __attribute__((force_align_arg_pointer, noipa)) BeginBorrowed(
        const volatile Arguments* arguments);
    static void Publish(void* record, void* owner);
    static void CopyTransform(const void* matrix);
    static void SetIdentity();
};

}  // namespace nfs::render
