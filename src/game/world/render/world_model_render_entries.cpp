#include "game/world/render/world_model_render_arguments.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {
struct WorldModelRenderEntries {
    static_assert(sizeof(WorldModel::DrawArguments) == 20);
    static_assert(sizeof(WorldModel::NodeArguments) == 24);
    static_assert(sizeof(WorldModel::RenderArguments) == 8);
    static void Draw(WorldModel* model, const WorldModel::DrawArguments& arguments) {
        model->RenderItemArgument(arguments);
    }
    static void Node(WorldModel* model, const WorldModel::NodeArguments& arguments) {
        model->RenderNodeArgument(arguments);
    }
    static void Render(WorldModel* model, const WorldModel::RenderArguments& arguments) {
        model->RenderArgument(arguments);
    }
};
__attribute__((naked)) void NFS_THISCALL WorldModel_RenderModel(
        void*, void*, void*, unsigned, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $20"
                 :: "i"(&WorldModelRenderEntries::Draw));
}
}  // namespace nfs::world
namespace nfs::sweep19 {
__attribute__((naked)) void NFS_THISCALL WorldModel_RenderNode(
        void*, void*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $24"
                 :: "i"(&world::WorldModelRenderEntries::Node));
}
}  // namespace nfs::sweep19
namespace nfs::frontend {
__attribute__((naked)) void NFS_THISCALL WorldModel_Render(void*, void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&world::WorldModelRenderEntries::Render));
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0073b9c0, nfs::world::WorldModel_RenderModel);
NFS_DIAGNOSTIC_CODE(0x0073b9c0, nfs::world::WorldModel_RenderModel);
NFS_BIND_CODE(0x00749be0, nfs::sweep19::WorldModel_RenderNode);
NFS_DIAGNOSTIC_CODE(0x00749be0, nfs::sweep19::WorldModel_RenderNode);
NFS_BIND_CODE(0x007536b0, nfs::frontend::WorldModel_Render);
NFS_DIAGNOSTIC_CODE(0x007536b0, nfs::frontend::WorldModel_Render);
