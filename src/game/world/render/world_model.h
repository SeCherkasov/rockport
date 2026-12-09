#pragma once

#include <cstddef>

namespace nfs::world {

// Used prefix of a pooled world model. No complete allocation size is assumed.
struct __attribute__((may_alias)) WorldModel {
    void* volatile next;
    void* volatile previous;
    void* volatile primaryModel;
    void* volatile secondaryModel;
    void* volatile selectionTree;
    unsigned selectedNode;
    unsigned childMask;
    unsigned lastRenderedFrame;
    int distanceFrame;
    float nearestDistance;
    unsigned char hasTransform;
    unsigned char renderInMode3;
    unsigned char unknown2a;
    unsigned char renderLightContext;
    unsigned char unknown2c;
    unsigned char unknown2d;
    unsigned char unknown2e[2];
    void* volatile spaceNode;
    unsigned char unknown34[0xc];
    float transform[16];
    unsigned unknown80;
    unsigned unknown84;

    void SetMatrix(const void* matrix);
    void Destroy();
    static void CloseAll();
    void AttachReplacementTextureTable(void* const volatile& table,
        const volatile unsigned& count);
    void GetLocalBoundingBox(void* const volatile& minimum,
        void* const volatile& maximum);
    void Render(void* view, unsigned flags);
    void RenderItem(void* item, void* view, unsigned flags, void* attachment,
        const void* matrix);
    void RenderNode(void* tree, unsigned index, void* view, unsigned flags,
        void* attachment, const void* matrix);

    static WorldModel* InitializeFromName(void* storage, const volatile unsigned& name,
        const void* const volatile& matrix, const volatile unsigned& flags);
    static WorldModel* InitializeFromNames(void* storage,
        const unsigned* volatile& names, const void* const volatile& matrix,
        const volatile unsigned& flags);
    static WorldModel* InitializeAttached(void* storage, void* const volatile& node,
        const unsigned* volatile& names, const volatile unsigned& flags);
    static WorldModel* InitializeFromTree(void* storage, void* const volatile& tree,
        const volatile unsigned& index, const volatile unsigned& flags);
    static void InitializeAttachedTree(void* storage, void* const volatile& node,
        const void* const volatile& matrix, void* const volatile& tree,
        const volatile unsigned& index, const volatile unsigned& flags);

private:
    friend struct WorldModelResourceEntries;
    friend struct WorldModelRenderEntries;
    struct DrawArguments;
    struct NodeArguments;
    struct RenderArguments;
    struct DrawFrame;
    unsigned GetLocalBoundingBoxArgument(void* const volatile& minimum,
        void* const volatile& maximum);
    void RenderArgument(const RenderArguments& arguments);
    void RenderNodeArgument(const NodeArguments& arguments);
    void RenderItemArgument(const DrawArguments& arguments);
    static void RunDraw(void* payload);
    static void ReleaseDraw(void* payload);
    static void EmitDraw(void* payload);
};

static_assert(offsetof(WorldModel, next) == 0);
static_assert(offsetof(WorldModel, previous) == 4);
static_assert(offsetof(WorldModel, primaryModel) == 8);
static_assert(offsetof(WorldModel, secondaryModel) == 0xc);
static_assert(offsetof(WorldModel, selectionTree) == 0x10);
static_assert(offsetof(WorldModel, selectedNode) == 0x14);
static_assert(offsetof(WorldModel, childMask) == 0x18);
static_assert(offsetof(WorldModel, lastRenderedFrame) == 0x1c);
static_assert(offsetof(WorldModel, distanceFrame) == 0x20);
static_assert(offsetof(WorldModel, nearestDistance) == 0x24);
static_assert(offsetof(WorldModel, hasTransform) == 0x28);
static_assert(offsetof(WorldModel, renderInMode3) == 0x29);
static_assert(offsetof(WorldModel, unknown2a) == 0x2a);
static_assert(offsetof(WorldModel, renderLightContext) == 0x2b);
static_assert(offsetof(WorldModel, unknown2d) == 0x2d);
static_assert(offsetof(WorldModel, spaceNode) == 0x30);
static_assert(offsetof(WorldModel, transform) == 0x40);
static_assert(offsetof(WorldModel, transform) + 12 * sizeof(float) == 0x70);
static_assert(offsetof(WorldModel, unknown80) == 0x80);
static_assert(offsetof(WorldModel, unknown84) == 0x84);

}  // namespace nfs::world
