#include "game/world/spatial/spacenode.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/file/archives/chunk_registration.h"
#include "game/world/render/world_model_render_arguments.h"

#include "core/field.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
}
namespace nfs::sweep06 {
void Shuffle_45ecf0(void*, void*, void*);
}
namespace nfs::world {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
long double SquareRoot(long double value) {
    long double result;
    asm("fsqrt" : "=t"(result) : "0"(value));
    return result;
}
}
void WorldModel::Render(void* view, unsigned flags) {
    RenderArguments arguments{view, flags};
    RenderArgument(arguments);
}
void WorldModel::RenderArgument(const RenderArguments& arguments) {
    if (distanceFrame !=
        __builtin_bit_cast(int, ::nfs::render::RenderFrameStamp())) {
        ::nfs::StoreWord(this, offsetof(WorldModel, nearestDistance),
                        0x497423f0u);
        distanceFrame = __builtin_bit_cast(int, ::nfs::render::RenderFrameStamp());
    }

    void* const subject = arguments.view;
    void* const head = At<void*>(subject, offsetof(::nfs::render::SceneView, firstCameraMover));
    if (head != static_cast<unsigned char*>(subject) + offsetof(::nfs::render::SceneView, firstCameraMover) &&
        head != nullptr) {
        void* const node = static_cast<unsigned char*>(head) - 4;
        const int kind = At<int>(subject, offsetof(::nfs::render::SceneView, index));
        if (node != nullptr && (kind == 1 || kind == 2 || kind == 3)) {
            void* const holder = spaceNode;
            void* const origin =
                holder != nullptr
                    ? static_cast<void*>(static_cast<unsigned char*>(holder) +
                                         0x60u)
                    : static_cast<void*>(transform);
            void* const where = At<void*>(node, 0x1cu);

            const long double dx = static_cast<long double>(
                                       At<float>(where, 0x40u)) -
                                   At<float>(origin, 0x30u);
            const long double dy = static_cast<long double>(
                                       At<float>(where, 0x44u)) -
                                   At<float>(origin, 0x34u);
            const long double dz = static_cast<long double>(
                                       At<float>(where, 0x48u)) -
                                   At<float>(origin, 0x38u);
            const long double distance = SquareRoot(dz * dz + dy * dy + dx * dx);

            const long double carried =
                nearestDistance;
            nearestDistance =
                static_cast<float>(carried < distance ? carried : distance);
        }
    }

    void* chosen = primaryModel;
    if (chosen == nullptr) {
        void* const table = selectionTree;
        chosen = table != nullptr
                     ? At<void*>(table, (selectedNode + 1u) << 4)
                     : nullptr;
    }

    const unsigned flags = arguments.flags;
    if ((flags & 0x800) != 0) {
        void* const forced = secondaryModel;
        if (forced == nullptr) {
            return;
        }
        chosen = forced;
    }

    if (chosen == nullptr) {
        return;
    }
    void* const record = At<void*>(chosen, 0x0cu);
    if (record == nullptr) {
        return;
    }

    if ((flags & 0x200000) != 0) {
        if (unknown2d == 0) {
            return;
        }
        const unsigned char state = At<unsigned char>(record, 0x18u);
        if ((flags & 0x2000) != 0) {
            if (state != 0) {
                return;
            }
        } else if (state == 0) {
            return;
        }
    }

    float matrix[16];
    unsigned char* source;
    void* extra;

    void* const holder = spaceNode;
    if (holder == nullptr) {
        extra = nullptr;
        source = reinterpret_cast<unsigned char*>(transform);
        math::CopyMatrix4x4_444fe0(matrix, source);
    } else {
        if (At<int>(holder, 0xf4u) != 0) {
            ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(holder));
        }
        const int mode = Global<int>(NFS_AT(data_009017D0));
        extra = At<void*>(spaceNode, 0xf8u);
        source = static_cast<unsigned char*>(holder) + 0x20u;

        if (mode == 0 && extra != nullptr) {
            return;
        }
        if (extra == nullptr) {
            math::CopyMatrix4x4_444fe0(matrix, source);
        } else {
            sweep06::Shuffle_45ecf0(
                matrix, source, static_cast<unsigned char*>(extra) + 0x40u);
        }
    }

    void* const depthView = arguments.view;
    const int threshold = At<int>(depthView, offsetof(::nfs::render::SceneView, minimumPixelSize));
    if (static_cast<::nfs::render::SceneView*>(depthView)->ProjectedSphereSize(matrix + 12, 35.0f) < threshold) {
        return;
    }

    if (file::ChunkModelReference::QueryBounds(arguments.view, chosen, reinterpret_cast<unsigned>(matrix)) == 0) {
        return;
    }

    void* const table = selectionTree;
    void* const drawView = arguments.view;
    if (table != nullptr) {
        const unsigned drawFlags = arguments.flags;
        const unsigned index = selectedNode;
        RenderNode(table, index, drawView, drawFlags, extra, source);
    } else {
        const unsigned drawFlags = arguments.flags;
        RenderItem(chosen, drawView, drawFlags, extra, source);
    }
    lastRenderedFrame = ::nfs::render::ReadRenderFrameStampVolatile();
}
void WorldModel::RenderNode(void* tree, unsigned index, void* view, unsigned flags,
                            void* attachment, const void* matrix) {
    NodeArguments arguments{tree, index, view, flags, attachment, matrix};
    RenderNodeArgument(arguments);
}
void WorldModel::RenderNodeArgument(const NodeArguments& arguments) {
    const unsigned initialIndex = arguments.index;
    void* const base = arguments.tree;
    auto* const node = static_cast<unsigned char*>(base) + initialIndex * 16u + 8u;
    void* const item = At<void*>(node, 8);
    if (item != nullptr && At<void*>(item, 0xc) != nullptr) {
        const void* const matrix = arguments.matrix;
        void* const attachment = arguments.attachment;
        const unsigned flags = arguments.flags;
        void* const view = arguments.view;
        RenderItem(item, view, flags, attachment, matrix);
    }
    unsigned count = At<unsigned char volatile>(node, 0xe);
    if (count == 0) return;
    unsigned child = 0;
    do {
        const unsigned index = arguments.index;
        if (selectedNode != index || (childMask & (1u << (child & 31u))) != 0) {
            const unsigned target = At<unsigned char volatile>(node, 0xf) + child;
            if ((At<unsigned char volatile>(base, target * 16u + 0x14) & 1u) == 0) {
                const void* const matrix = arguments.matrix;
                void* const attachment = arguments.attachment;
                const unsigned flags = arguments.flags;
                void* const view = arguments.view;
                RenderNode(base, target, view, flags, attachment, matrix);
            }
        }
        count = At<unsigned char volatile>(node, 0xe);
        ++child;
    } while (child < count);
}
}  // namespace nfs::world
