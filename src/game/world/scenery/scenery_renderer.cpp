#include "game/world/scenery/scenery_renderer.h"
#include "game/render/scene/frame_matrices.h"
#include "game/world/scenery/grandscenerycullinfo.h"
#include "game/render/scene/model_renderer.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <cstddef>

namespace nfs::world {

struct __attribute__((may_alias)) SceneryRenderer::RenderArguments {
    render::SceneView* volatile view;
    unsigned volatile request;
};

// One bucket stride is known; the owner need not contain exactly twelve.
struct __attribute__((may_alias)) SceneryRenderer::Bucket {
    unsigned char unknown00[0x80];
    render::SceneView* volatile view;
    unsigned char unknown84[4];
    SceneryBucketItem* volatile first;
    SceneryBucketItem* volatile end;
    unsigned char unknown90[0x40];
};

struct SceneryRenderer::RequestPolicy {
    unsigned seed = 0;
    unsigned requireMask = 0;
    unsigned rejectMask = 0;
    unsigned singled;

    explicit RequestPolicy(unsigned request) : singled(request & 0x100u) {
        if ((request & 1u) != 0) seed = 0x1000u;
        if ((request & 0x400u) != 0) requireMask = 0x100000u;
        if ((request & 0x80u) != 0) seed |= 0x100u;
        if ((request & 0x10u) != 0) requireMask = 0x2000u;
        else if ((request & 8u) != 0) rejectMask = 0x2000u;
        if (singled != 0 || (request & 0x2200u) != 0)
            requireMask = 0x10000u;
        if ((request & 0x800u) != 0) rejectMask |= 0x400000u;
        if ((request & 0x1000u) != 0) requireMask = 0x1000000u;
    }

    bool Selects(unsigned state) const {
        const bool unfiltered = requireMask == 0 && rejectMask == 0;
        const bool required = requireMask != 0 && (requireMask & state) != 0;
        const bool notRejected = rejectMask != 0 && (rejectMask & state) == 0;
        return unfiltered || required || notRejected;
    }
};

namespace {

template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

}  // namespace

SceneryRenderer::Bucket* SceneryRenderer::SelectBucket(
        GrandSceneryCullInfo& scenery, RenderArguments& arguments,
        unsigned& index) {
    const int count = At<int>(&scenery, 0x9c0);
    index = 0;
    if (count <= 0) return nullptr;
    unsigned address = reinterpret_cast<unsigned>(&scenery);
    do {
        auto* const bucket = reinterpret_cast<Bucket*>(address);
        render::SceneView* const view = arguments.view;
        if (bucket->view == view) return bucket;
        ++index;
        address += sizeof(Bucket);
    } while (index < static_cast<unsigned>(count));
    return nullptr;
}

bool SceneryRenderer::DescriptorVisible(unsigned descriptor) {
    if ((descriptor & 0x80000u) != 0 &&
        Global<int>(NFS_AT(bss_00982B9C)) != 0) return false;
    // A zero global after the first test still reaches this independent test.
    if ((descriptor & 0x40000u) != 0 &&
        Global<int>(NFS_AT(bss_00982B9C)) == 0 &&
        (descriptor & 0x100u) == 0) return false;
    return true;
}

unsigned SceneryRenderer::BuildState(const RequestPolicy& policy,
        unsigned request, unsigned descriptor, unsigned tag) {
    unsigned state = policy.seed;
    if ((descriptor & 0x80u) != 0) state |= 0x2000u;
    if ((descriptor & 0x1000000u) != 0) state |= 0x100000u;
    if ((descriptor & 0x100u) != 0) state |= 0x1020000u;
    if ((descriptor & 0x400000u) != 0) state |= 0x40000u;
    if ((descriptor & 0x20000u) != 0) state |= 0x800000u;
    if ((descriptor & 0x80000u) != 0) state |= 0x400000u;
    if ((request & 0x200u) != 0) {
        const bool veto = (descriptor & 0x4000000u) != 0;
        if ((descriptor & 0x100000u) != 0 && !veto) state |= 0x10000u;
        if ((descriptor & 0x200000u) != 0 && !veto) state |= 0x10000u;
        if ((descriptor & 0x40000000u) != 0) state |= 0x10000u;
    }
    if ((request & 0x2000u) != 0 && (descriptor & 0x40000000u) != 0)
        state |= 0x10000u;
    if (policy.singled != 0) {
        if ((descriptor & 0x100000u) != 0) state |= 0x10000u;
        if ((descriptor & 0x200000u) != 0) state |= 0x10000u;
        if ((descriptor & 0x40000000u) != 0) state |= 0x10000u;
    }
    if (tag == 2u) state |= 4u;
    return state;
}

void SceneryRenderer::SubmitItem(volatile SceneryBucketItem& item, RenderArguments& arguments,
        const RequestPolicy& policy, unsigned request) {
    const unsigned raw = item.taggedModel;
    auto* const model = reinterpret_cast<render::SceneModel*>(raw & ~3u);
    Global<void*>(NFS_AT(bss_009A3A78)) = model;
    // Publication can alias the item or descriptor: both are read again here.
    const unsigned descriptor = At<unsigned>(item.descriptor, 0x18);
    const unsigned state = BuildState(policy, request, descriptor, raw & 3u);
    if (!policy.Selects(state)) return;
    void* transform = item.transform;
    render::SceneView* const view = arguments.view;
    if (transform == nullptr) {
        transform = render::DefaultWorldTransform();
    }
    render::ModelRenderer::PrepareVisibleElements(
        view, model, transform, nullptr, state, nullptr);
    // A filtered item leaves the published model untouched, as in native.
    Global<void*>(NFS_AT(bss_009A3A78)) = nullptr;
}

unsigned SceneryRenderer::RenderBorrowed(GrandSceneryCullInfo& scenery,
                                        RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 8);
    static_assert(sizeof(Bucket) == 0xd0);
    static_assert(offsetof(Bucket, view) == 0x80);
    static_assert(offsetof(Bucket, first) == 0x88);
    static_assert(offsetof(Bucket, end) == 0x8c);
    unsigned request = arguments.request;
    const RequestPolicy policy(request);
    unsigned index;
    Bucket* const bucket = SelectBucket(scenery, arguments, index);
    if (bucket == nullptr) return index;
    unsigned cursor = reinterpret_cast<unsigned>(bucket->first);
    unsigned end = reinterpret_cast<unsigned>(bucket->end);
    if (cursor >= end) return index;
    do {
        auto& item = *reinterpret_cast<volatile SceneryBucketItem*>(cursor);
        const unsigned descriptor = At<unsigned>(item.descriptor, 0x18);
        if (DescriptorVisible(descriptor)) {
            SubmitItem(item, arguments, policy, request);
            // Native72420D reloads EBX only on this path, including when the
            // policy filters the item. Dropped descriptors retain held EBX.
            request = arguments.request;
        }
        // Native reads end before advancing the cursor, after any submission.
        end = reinterpret_cast<unsigned>(bucket->end);
        cursor += sizeof(SceneryBucketItem);
    } while (cursor < end);
    return end;
}

void SceneryRenderer::Render(GrandSceneryCullInfo& scenery,
                            render::SceneView& view, unsigned request) {
    RenderArguments arguments{&view, request};
    RenderBorrowed(scenery, arguments);
}

struct SceneryRendererEntry {
    static __attribute__((noinline, used)) unsigned Render(
            GrandSceneryCullInfo* scenery, void* arguments) {
        return SceneryRenderer::RenderBorrowed(
            *scenery, *static_cast<SceneryRenderer::RenderArguments*>(arguments));
    }
};

// ECX owner and two borrowed physical cells; preserve native EAX and ret8.
__attribute__((naked, noinline)) void NFS_THISCALL
GrandSceneryCullInfo_StuffScenery([[maybe_unused]] void* self,
        [[maybe_unused]] void* view, [[maybe_unused]] unsigned request) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&SceneryRendererEntry::Render));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00723fa0, nfs::world::GrandSceneryCullInfo_StuffScenery);
NFS_DIAGNOSTIC_CODE(0x00723fa0, nfs::world::GrandSceneryCullInfo_StuffScenery);
