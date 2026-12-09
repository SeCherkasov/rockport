#include "game/world/render/world_model.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {
namespace {

struct __attribute__((may_alias)) NameArguments {
    unsigned volatile name;
    const void* volatile matrix;
    unsigned volatile flags;
};
struct __attribute__((may_alias)) NamesArguments {
    const unsigned* volatile names;
    const void* volatile matrix;
    unsigned volatile flags;
};
struct __attribute__((may_alias)) AttachedArguments {
    void* volatile node;
    const unsigned* volatile names;
    unsigned volatile flags;
};
struct __attribute__((may_alias)) TreeArguments {
    void* volatile tree;
    unsigned volatile index;
    unsigned volatile flags;
};
struct __attribute__((may_alias)) AttachedTreeArguments {
    void* volatile node;
    const void* volatile matrix;
    void* volatile tree;
    unsigned volatile index;
    unsigned volatile flags;
};
static_assert(sizeof(NameArguments) == 0xc);
static_assert(sizeof(NamesArguments) == 0xc);
static_assert(sizeof(AttachedArguments) == 0xc);
static_assert(sizeof(TreeArguments) == 0xc);
static_assert(sizeof(AttachedTreeArguments) == 0x14);

}  // namespace

struct WorldModelConstructionEntries {
    __attribute__((used, noinline)) static WorldModel* Name(
        void* storage, NameArguments& arguments) {
        return WorldModel::InitializeFromName(storage, arguments.name,
            arguments.matrix, arguments.flags);
    }
    __attribute__((used, noinline)) static WorldModel* Names(
        void* storage, NamesArguments& arguments) {
        return WorldModel::InitializeFromNames(storage, arguments.names,
            arguments.matrix, arguments.flags);
    }
    __attribute__((used, noinline)) static WorldModel* Attached(
        void* storage, AttachedArguments& arguments) {
        return WorldModel::InitializeAttached(storage, arguments.node,
            arguments.names, arguments.flags);
    }
    __attribute__((used, noinline)) static WorldModel* Tree(
        void* storage, TreeArguments& arguments) {
        return WorldModel::InitializeFromTree(storage, arguments.tree,
            arguments.index, arguments.flags);
    }
    __attribute__((used, noinline)) static void AttachedTree(
        void* storage, AttachedTreeArguments& arguments) {
        WorldModel::InitializeAttachedTree(storage, arguments.node,
            arguments.matrix, arguments.tree, arguments.index, arguments.flags);
    }
};

__attribute__((naked, noinline)) void* NFS_THISCALL Construct_75a130(
    [[maybe_unused]] void* storage, [[maybe_unused]] unsigned name,
    [[maybe_unused]] void* matrix, [[maybe_unused]] unsigned char flags) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $12\n\t"
        : : "i"(&WorldModelConstructionEntries::Name));
}

__attribute__((naked, noinline)) void* NFS_THISCALL Construct_75a200(
    [[maybe_unused]] void* storage, [[maybe_unused]] const unsigned* names,
    [[maybe_unused]] void* matrix, [[maybe_unused]] unsigned char flags) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $12\n\t"
        : : "i"(&WorldModelConstructionEntries::Names));
}

__attribute__((naked, noinline)) void* NFS_THISCALL Construct_75a400(
    [[maybe_unused]] void* storage, [[maybe_unused]] void* node,
    [[maybe_unused]] const unsigned* names, [[maybe_unused]] unsigned char flags) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $12\n\t"
        : : "i"(&WorldModelConstructionEntries::Attached));
}

__attribute__((naked, noinline)) void NFS_THISCALL WorldModel_Construct(
    [[maybe_unused]] void* storage, [[maybe_unused]] void* node,
    [[maybe_unused]] void* matrix, [[maybe_unused]] void* tree,
    [[maybe_unused]] unsigned index, [[maybe_unused]] int flags) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $20\n\t"
        : : "i"(&WorldModelConstructionEntries::AttachedTree));
}

}  // namespace nfs::world

namespace nfs::sweep19 {

__attribute__((naked, noinline)) void* NFS_THISCALL WorldModel_WorldModel(
    [[maybe_unused]] void* storage, [[maybe_unused]] void* tree,
    [[maybe_unused]] unsigned index, [[maybe_unused]] unsigned char flags) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $12\n\t"
        : : "i"(&world::WorldModelConstructionEntries::Tree));
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x0075a130, nfs::world::Construct_75a130);
NFS_DIAGNOSTIC_CODE(0x0075a130, nfs::world::Construct_75a130);
NFS_BIND_CODE(0x0075a200, nfs::world::Construct_75a200);
NFS_DIAGNOSTIC_CODE(0x0075a200, nfs::world::Construct_75a200);
NFS_BIND_CODE(0x0075a400, nfs::world::Construct_75a400);
NFS_DIAGNOSTIC_CODE(0x0075a400, nfs::world::Construct_75a400);
NFS_BIND_CODE(0x0075a520, nfs::sweep19::WorldModel_WorldModel);
NFS_DIAGNOSTIC_CODE(0x0075a520, nfs::sweep19::WorldModel_WorldModel);
NFS_BIND_CODE(0x00757670, nfs::world::WorldModel_Construct);
NFS_DIAGNOSTIC_CODE(0x00757670, nfs::world::WorldModel_Construct);
