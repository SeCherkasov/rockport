#include "platform/render/materials.h"
#include "game/render/geometry/quad_buffers.h"
#include "game/render/shaders/alpha_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/render.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
struct __attribute__((may_alias)) QuadBuffers::Arguments {
    const volatile unsigned* volatile format;
    unsigned volatile countOrData;
};
struct __attribute__((may_alias)) QuadBuffers::LockArguments {
    unsigned volatile countOrData;
};

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

void* Device() { return At<void*>(reinterpret_cast<void*>(NFS_AT(bss_00982BDC)), 0); }
void* Effect() {
    void* const owner = At<void*>(reinterpret_cast<void*>(NFS_AT(bss_00982C80)), 0);
    return At<void*>(owner, 0x48);
}
}  // namespace

constinit detail::QuadBufferStorage detail::quadBufferStorage{};

long QuadBuffers::Create(QuadBufferState& state, const volatile unsigned& format,
                        const volatile unsigned& quadCount) {
    Arguments arguments{&format, reinterpret_cast<unsigned>(&quadCount)};
    return CreateBorrowed(state, arguments);
}

long QuadBuffers::CreateParticles(const volatile unsigned& quadCount) {
    const unsigned format = 0;
    return Create(Global(), format, quadCount);
}

long QuadBuffers::CreateBorrowed(QuadBufferState& state, Arguments& arguments) {
    void* const device = Device();
    auto* const count = reinterpret_cast<const volatile unsigned*>(arguments.countOrData);
    state.quadCapacity = *count;
    const volatile unsigned* const format = arguments.format;
    state.vertices = nullptr;
    state.unk_10 = 0;
    state.unk_25 = 1;
    state.locked = 0;
    state.applyBlend = 0;
    state.vertexCapacity = *count * 4u;
    state.vertexStride = 24;
    state.startVertex = 0;
    state.vertexData = nullptr;
    state.vertexEnd = nullptr;
    static_cast<void>(*format);
    const unsigned vertexBytes = (state.vertexCapacity + 10u) * 24u;
    platform::render::CreateBuffer(device, vertexBytes, false, const_cast<void**>(&state.vertices));
    platform::render::CreateBuffer(device, *count * 12u, false, const_cast<void**>(&state.indices));

    void* const indices = state.indices;
    arguments.countOrData = 0;
    // Native lends its second physical stack word to Lock, after retaining count.
    platform::render::MapBuffer(indices, 0, 0, reinterpret_cast<void**>(const_cast<unsigned*>(&arguments.countOrData)), ::nfs::platform::render::MapAccess::Write);
    FillIndices(arguments, *count);
    return platform::render::UnlockBuffer(state.indices);
}

void QuadBuffers::WriteIndex(Arguments& arguments, unsigned offset, unsigned value) {
    At<unsigned short>(reinterpret_cast<void*>(arguments.countOrData), offset) =
        static_cast<unsigned short>(value);
}

void QuadBuffers::FillIndices(Arguments& arguments, const volatile unsigned& quadCount) {
    unsigned vertex = 1;
    unsigned quad = 0;
    if (quadCount == 0) return;
    do {
        WriteIndex(arguments, 0, vertex + 2u);
        WriteIndex(arguments, 2, vertex - 1u);
        WriteIndex(arguments, 4, vertex);
        WriteIndex(arguments, 6, vertex);
        WriteIndex(arguments, 8, vertex + 1u);
        WriteIndex(arguments, 10, vertex + 2u);
        arguments.countOrData = arguments.countOrData + 12u;
        vertex += 4u;
        ++quad;
    } while (quad < quadCount);
}

void* QuadBuffers::Lock(QuadBufferState& state, const volatile unsigned& quadCount) {
    LockArguments arguments{reinterpret_cast<unsigned>(&quadCount)};
    return LockBorrowed(state, arguments);
}

void* QuadBuffers::LockBorrowed(QuadBufferState& state, LockArguments& arguments) {
    auto* const count = reinterpret_cast<const volatile unsigned*>(arguments.countOrData);
    state.unk_25 = 1;
    unsigned vertices = *count * 4u;
    const unsigned capacity = state.vertexCapacity;
    if (vertices > capacity) {
        if (state.unk_10 != 0) state.unk_25 = 1;
        vertices = capacity;
    }
    void* const buffer = state.vertices;
    state.unk_34 = 1;
    state.vertexCount = vertices;
    state.startVertex = 0;
    if (buffer == nullptr) return nullptr;

    const unsigned bytes = state.vertexStride * vertices;
    state.unk_25 = 0;
    state.unk_10 = 0;
    arguments.countOrData = 0;
    const long result = platform::render::MapBuffer(buffer, 0, bytes, reinterpret_cast<void**>(const_cast<unsigned*>(&arguments.countOrData)), ::nfs::platform::render::MapAccess::Write);
    if (result != 0) return reinterpret_cast<void*>(arguments.countOrData);

    const unsigned start = state.unk_10;
    state.startVertex = start;
    state.unk_10 = start + vertices;
    const unsigned data = arguments.countOrData;
    const unsigned end = data + vertices * 24u;
    state.locked = 1;
    state.vertexData = reinterpret_cast<void*>(data);
    state.vertexCurrent = reinterpret_cast<void*>(data);
    state.vertexEnd = reinterpret_cast<void*>(end);
    return reinterpret_cast<void*>(data);
}

unsigned QuadBuffers::Draw(QuadBufferState& state) {
    void* const device = Device();
    platform::render::SetStreamSource(device, 0, state.vertices, 0, 24);
    platform::render::SetIndices(device, state.indices);
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::BlendEnabled, 1);
    if (state.applyBlend) AlphaState::SetBlend(1, 5, 2);
    ::nfs::platform::render::SetPipelineProperty(Device(), ::nfs::platform::render::gpu::PipelineProperty::ColourMask, 7);

    unsigned result = state.startVertex >> 2;
    const unsigned startIndex = result * 6u;
    const unsigned primitives = state.vertexCount >> 1;
    if (static_cast<int>(primitives) > 0) {
        platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect()), 0);
        platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(Effect()));
        const unsigned vertices = state.vertexCount;
        const unsigned first = state.startVertex;
        platform::render::SubmitIndexed(device, ::nfs::platform::render::gpu::Primitive::Triangles, 0, startIndex, (primitives) * 3u, first, vertices);
        result = static_cast<unsigned>(platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect())));
    }
    state.vertexCount = 0;
    return result;
}

struct QuadBufferEntries {
    static long Create(QuadBufferState* state, void* arguments) {
        return QuadBuffers::CreateBorrowed(*state,
            *static_cast<QuadBuffers::Arguments*>(arguments));
    }
    static void* Lock(QuadBufferState* state, void* arguments) {
        return QuadBuffers::LockBorrowed(*state,
            *static_cast<QuadBuffers::LockArguments*>(arguments));
    }
};

// Native thiscall2/RET8: preserve the physical Lock output slot.
__attribute__((naked, noinline)) long NFS_THISCALL CreateQuadBuffers_6c0e80(
        [[maybe_unused]] QuadBufferState* state,
        [[maybe_unused]] const unsigned* format,
        [[maybe_unused]] const unsigned* count) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&QuadBufferEntries::Create));
}

// Native thiscall1/RET4: Lock owns the original argument word as its output.
__attribute__((naked, noinline)) void* NFS_THISCALL OpenQuadBuffer_6c0f80(
        [[maybe_unused]] QuadBufferState* state, [[maybe_unused]] const unsigned* count) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&QuadBufferEntries::Lock));
}

unsigned NFS_THISCALL DrawQuadBuffer_6c1010(QuadBufferState* state) {
    return QuadBuffers::Draw(*state);
}

long CreateParticleQuads_6c1390(const volatile unsigned* count) {
    return QuadBuffers::CreateParticles(*count);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c0e80, nfs::render::CreateQuadBuffers_6c0e80);
NFS_DIAGNOSTIC_CODE(0x006c0e80, nfs::render::CreateQuadBuffers_6c0e80);
NFS_BIND_CODE(0x006c0f80, nfs::render::OpenQuadBuffer_6c0f80);
NFS_DIAGNOSTIC_CODE(0x006c0f80, nfs::render::OpenQuadBuffer_6c0f80);
NFS_BIND_CODE(0x006c1010, nfs::render::DrawQuadBuffer_6c1010);
NFS_DIAGNOSTIC_CODE(0x006c1010, nfs::render::DrawQuadBuffer_6c1010);
NFS_BIND_CODE(0x006c1390, nfs::render::CreateParticleQuads_6c1390);
NFS_DIAGNOSTIC_CODE(0x006c1390, nfs::render::CreateParticleQuads_6c1390);
