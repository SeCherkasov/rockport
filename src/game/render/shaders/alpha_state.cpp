#include "platform/render/materials.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/shaders/shader_types.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

constinit unsigned detail::cachedAlphaWords[detail::kCachedAlphaWordCount]{};
static_assert(sizeof(detail::cachedAlphaWords) == 0x14);

struct __attribute__((may_alias)) AlphaState::TestArguments {
    volatile unsigned enable;
    volatile unsigned reference;
};

struct __attribute__((may_alias)) AlphaState::BlendArguments {
    volatile unsigned enable;
    volatile unsigned source;
    volatile unsigned destination;
};

namespace {

enum CachedWord : unsigned {
    TestEnable, TestReference, BlendEnable, BlendSource, BlendDestination,
};
static_assert(BlendDestination + 1 == AlphaState::kCachedWordCount);

template<class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

template<class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

long SetDeviceState(platform::render::gpu::PipelineProperty state, unsigned value) {
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    return ::nfs::platform::render::SetPipelineProperty(device, state, value);
}

unsigned DecodeBlendFactor(unsigned encoded) {
    // Mesh/material records retain their on-disk blend-factor encoding.
    if (encoded == 14) return static_cast<unsigned>(platform::render::gpu::BlendFactor::Constant);
    if (encoded == 15) return static_cast<unsigned>(platform::render::gpu::BlendFactor::InverseConstant);
    if (encoded >= 1 && encoded <= 11) return encoded - 1;
    // Reserved/combined encodings were unsupported; do not alias them to
    // the native constant-colour factors or underflow the enum.
    return static_cast<unsigned>(platform::render::gpu::BlendFactor::Zero);
}

}  // namespace

long AlphaState::SetTestBorrowed(TestArguments& arguments) {
    static_assert(sizeof(TestArguments) == 8);
    if (Global<void*>(NFS_AT(bss_00982C80)) == nullptr) {
        SetDeviceState(platform::render::gpu::PipelineProperty::AlphaTest, arguments.enable);
        return SetDeviceState(platform::render::gpu::PipelineProperty::AlphaReference, arguments.reference);
    }
    const unsigned enable = arguments.enable;
    const unsigned reference = arguments.reference;
    volatile unsigned* const words = MutableCachedWords();
    words[TestEnable] = enable;
    words[TestReference] = reference;
    return static_cast<long>(enable);
}

long AlphaState::SetBlendBorrowed(BlendArguments& arguments) {
    static_assert(sizeof(BlendArguments) == 12);
    if (Global<void*>(NFS_AT(bss_00982C80)) == nullptr) {
        SetDeviceState(platform::render::gpu::PipelineProperty::BlendEnabled, arguments.enable);
        SetDeviceState(platform::render::gpu::PipelineProperty::BlendSource, DecodeBlendFactor(arguments.source));
        return SetDeviceState(platform::render::gpu::PipelineProperty::BlendDestination, DecodeBlendFactor(arguments.destination));
    }
    const unsigned enable = arguments.enable;
    const unsigned source = DecodeBlendFactor(arguments.source);
    const unsigned destination = DecodeBlendFactor(arguments.destination);
    volatile unsigned* const words = MutableCachedWords();
    words[BlendEnable] = enable;
    words[BlendSource] = source;
    words[BlendDestination] = destination;
    return static_cast<long>(enable);
}

long AlphaState::SetTest(unsigned enable, unsigned reference) {
    TestArguments arguments{enable, reference};
    return SetTestBorrowed(arguments);
}

long AlphaState::SetBlend(unsigned enable, unsigned source, unsigned destination) {
    BlendArguments arguments{enable, source, destination};
    return SetBlendBorrowed(arguments);
}

void AlphaState::ResetCachedDefaults() {
    volatile unsigned* const words = MutableCachedWords();
    words[TestEnable] = 0;
    words[TestReference] = 0;
    words[BlendEnable] = 0;
    words[BlendSource] = static_cast<unsigned>(platform::render::gpu::BlendFactor::SourceAlpha);
    words[BlendDestination] = static_cast<unsigned>(platform::render::gpu::BlendFactor::InverseSourceAlpha);
}

long AlphaState::Commit() {
    void* const owner = Global<void*>(NFS_AT(bss_00982C80));
    void* const effect = At<void*>(owner, __builtin_offsetof(ShaderBase, material));
    void* const handle = At<void*>(At<void*>(owner, 0x44), 0x9c);
    return ::nfs::platform::render::MaterialSetIntArray(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), CachedWords(), kCachedWordCount);
}

struct AlphaStateEntry {
    static __attribute__((noinline, used)) long Test(void* arguments) {
        return AlphaState::SetTestBorrowed(
            *static_cast<AlphaState::TestArguments*>(arguments));
    }
    static __attribute__((noinline, used)) long Blend(void* arguments) {
        return AlphaState::SetBlendBorrowed(
            *static_cast<AlphaState::BlendArguments*>(arguments));
    }
};

// Borrow the caller's cells: later values are read after device callbacks.
__attribute__((naked, noinline)) void SetAlphaTest_6c67c0(
        [[maybe_unused]] unsigned enable, [[maybe_unused]] unsigned reference) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&AlphaStateEntry::Test));
}

__attribute__((naked, noinline)) void SetAlphaBlend_6c6810(
        [[maybe_unused]] unsigned enable, [[maybe_unused]] unsigned source,
        [[maybe_unused]] unsigned destination) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&AlphaStateEntry::Blend));
}

long CommitAlphaState_6c83a0() {
    return AlphaState::Commit();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c67c0, nfs::render::SetAlphaTest_6c67c0);
NFS_DIAGNOSTIC_CODE(0x006c67c0, nfs::render::SetAlphaTest_6c67c0);
NFS_BIND_CODE(0x006c6810, nfs::render::SetAlphaBlend_6c6810);
NFS_DIAGNOSTIC_CODE(0x006c6810, nfs::render::SetAlphaBlend_6c6810);
NFS_BIND_CODE(0x006c83a0, nfs::render::CommitAlphaState_6c83a0);
NFS_DIAGNOSTIC_CODE(0x006c83a0, nfs::render::CommitAlphaState_6c83a0);
