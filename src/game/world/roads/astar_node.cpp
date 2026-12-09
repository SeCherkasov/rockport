#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/roads/astar_node.h"
#include "game/world/roads/road_network_publication.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/world/roads/astarsearch.h"
#include "game/world/roads/path_finder_publication.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {

SearchNode* FindNode(SearchNodeLink* head, const volatile unsigned* arguments) {
    SearchNodeLink* current = head->next;
    if (current == head) return nullptr;

    // Native loads neither incoming word nor the table on an empty ring.
    // On a nonempty ring the full tag, wanted word and table are held once.
    const int tag = *reinterpret_cast<const volatile int*>(arguments + 1);
    const unsigned wanted = arguments[0];
    const unsigned table = ::nfs::world::VolatileRoadNetwork().nodes;
    do {
        auto* const node = reinterpret_cast<SearchNode*>(current);
        const unsigned road = static_cast<unsigned>(static_cast<int>(node->road_index));
        // Native SHL/ADD is low32 even for a negative signed WORD index.
        if (table + (road << 5) == wanted && node->incoming_link == tag) return node;
        current = current->next;
    } while (current != head);
    return nullptr;
}

__attribute__((noipa)) SearchNode* FindOpenArguments(
    AStarSearch* owner, const volatile unsigned* arguments) {
    auto* const head = reinterpret_cast<SearchNodeLink*>(
        reinterpret_cast<unsigned char*>(owner) + 0x44);
    return FindNode(head, arguments);
}
__attribute__((noipa)) SearchNode* FindClosedArguments(
    AStarSearch* owner, const volatile unsigned* arguments) {
    auto* const head = reinterpret_cast<SearchNodeLink*>(
        reinterpret_cast<unsigned char*>(owner) + 0x4c);
    return FindNode(head, arguments);
}
} // namespace

// Borrow the actual incoming words; C++ traversal decides emptiness before
// reading them. This also prevents eager compiler loads of by-value arguments.
__attribute__((naked)) SearchNode* NFS_THISCALL AStarSearch::FindOpenNode(
    [[maybe_unused]] AStarSearch* self, [[maybe_unused]] const void* end,
    [[maybe_unused]] int link) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P[find]\n\taddl $8, %%esp\n\tret $8"
                 : : [find] "i"(&FindOpenArguments));
}
__attribute__((naked)) SearchNode* NFS_THISCALL AStarSearch::FindClosedNode(
    [[maybe_unused]] AStarSearch* self, [[maybe_unused]] const void* end,
    [[maybe_unused]] int link) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P[find]\n\taddl $8, %%esp\n\tret $8"
                 : : [find] "i"(&FindClosedArguments));
}

// 0x0076D1E0. Five raw stack words; thiscall, RET 20, answers self.
// The pool callback precedes every x87 load. Costs reach _ftol directly
// on its register stack, without eager loads or memory round trips.
__attribute__((naked)) SearchNode* NFS_THISCALL SearchNode::Setup(
    [[maybe_unused]] SearchNode* self, [[maybe_unused]] SearchNode* parent,
    [[maybe_unused]] const void* node, [[maybe_unused]] int link,
    [[maybe_unused]] float cost, [[maybe_unused]] float estimate) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+4]\n\t"
        "test eax,eax\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "je L_astarnode_no_parent_%=\n\t"
        "mov ecx,DWORD PTR [%c[nodePool]]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4583872) "\n\t" // 0x0045F1C0
        "jmp L_astarnode_fields_%=\n\t"
        "L_astarnode_no_parent_%=:\n\t"
        "or eax,0xffffffff\n\t"
        "L_astarnode_fields_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "fld DWORD PTR [esp+0x14]\n\t"
        "mov WORD PTR [esi+8],ax\n\t"
        "mov ax,WORD PTR [esp+0x10]\n\t"
        "mov WORD PTR [esi+0xa],ax\n\t"
        "mov dx,WORD PTR [ecx+0xc]\n\t"
        "mov WORD PTR [esi+0xc],dx\n\t"
        "fdiv DWORD PTR [" NFS_ASM_AT(sharedWritableQuarter, +0x0, 0x00905ce4) "]\n\t" // 0x00905CE4
        "fadd DWORD PTR [" NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "]\n\t" // 0x008933D4
        "call " NFS_ASM_TRUNCATE_X87 "\n\t" // 0x007C4B80
        "fld DWORD PTR [esp+0x18]\n\t"
        "mov WORD PTR [esi+0xe],ax\n\t"
        "fdiv DWORD PTR [" NFS_ASM_AT(sharedWritableQuarter, +0x0, 0x00905ce4) "]\n\t"
        "fadd DWORD PTR [" NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "mov WORD PTR [esi+0x10],ax\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "ret 0x14\n\t"
        ".att_syntax prefix"
        :
        : [nodePool] "i"(kPathFinderNodePool.Immediate())
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}


} // namespace nfs::world

NFS_BIND_CODE(0x0076d1e0, nfs::world::SearchNode::Setup);
NFS_DIAGNOSTIC_CODE(0x0076d1e0, nfs::world::SearchNode::Setup);
NFS_BIND_CODE(0x0076d280, nfs::world::AStarSearch::FindOpenNode);
NFS_DIAGNOSTIC_CODE(0x0076d280, nfs::world::AStarSearch::FindOpenNode);
NFS_BIND_CODE(0x0076d2d0, nfs::world::AStarSearch::FindClosedNode);
NFS_DIAGNOSTIC_CODE(0x0076d2d0, nfs::world::AStarSearch::FindClosedNode);
