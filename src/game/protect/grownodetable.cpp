#include "game/containers/ordered_tree_cursor.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/containers/ordered_tree.h"
#include "game/containers/pair_range.h"
#include "game/memory/runtime_memory.h"
#include "game/lua/bindings/native_bindings.h"
#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/memory/user_data.h"
#include "game/lua/strings/interned_string.h"
#include "game/stl/trees/statictrees.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::protect {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using ResolveFn = void*(void*, void*);
using BuildReachFn = void NFS_THISCALL(void*, void*, void*);
using WrapFn = void NFS_THISCALL(void*, void*);
using RegisterFn = void NFS_THISCALL(void*, void*, void*);
using OpenViewFn = void NFS_THISCALL(void*, void*);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00618780 and 0x00618850, 203 and 206 bytes, cdecl with two stack words and
// a bare `ret`; both answer 1 on every path.
//
// They push a named handle onto the script machine's operand stack -- the top
// lives at machine+0x08 and each cell is eight bytes, a kind and a word. A null
// object pushes a bare zero cell and nothing else.
//
// Otherwise: a four-byte box from 0x00613F40 goes on as kind seven, the class
// name is interned by 0x00613EB0 and goes on as kind four, and then 0x00607D80
// resolves that name against the handler at machine->[0x10]+0x30 and writes the
// resolved pair back over the name's own cell. The resolved cell's kind decides
// where the value comes from: zero means it did not resolve and the value is
// read from machine->[0x10]+0x34 instead. It lands in the box at +0x08, and the
// name cell is popped, leaving the box on top.
//
// The two differ in three things and nothing else: the name, its length, and
// whether the box holds the object itself or the object's +0x08. The original
// also spells the handler address two ways -- `[eax+0x30]` against `add eax,0x2c`
// then `[eax+0x4]` -- which is the same address written differently.
//
// The original's tail is a switch over the box cell's kind with two arms, five
// and seven, whose bodies are identical; the kind is always seven here, since
// this function wrote it a dozen instructions earlier. It is carried over as
// written rather than folded, because the fold is our reasoning and not its.
template <auto Name, unsigned Length, bool ThroughField>
int PushNamedHandle(void* machine, void* object) {
    if (object == nullptr) {
        At<void*>(At<void*>(machine, 0x8), 0x0) = nullptr;
        At<unsigned char*>(machine, 0x8) = At<unsigned char*>(machine, 0x8) + 8;
        return 1;
    }

    void* const box = ::nfs::lua::UserData::Create(static_cast<::nfs::lua::ValueStack*>(machine), 4);
    unsigned char* const boxCell = At<unsigned char*>(machine, 0x8);
    At<unsigned>(boxCell, 0x0) = 7u;
    At<void*>(boxCell, 0x4) = box;
    At<unsigned char*>(machine, 0x8) = boxCell + 8;
    At<void*>(box, 0x10) = ThroughField ? At<void*>(object, 0x8) : object;

    unsigned char* const nameCell = At<unsigned char*>(machine, 0x8);
    // The resolve below overwrites this same word with a pointer, so the tag
    // goes in through StoreWord.
    ::nfs::StoreWord(nameCell, 0x0u, 4u);
    At<void*>(nameCell, 0x4) = ::nfs::lua::InternedString::Intern(
        static_cast<::nfs::lua::ValueStack*>(machine), reinterpret_cast<const char*>(Name.Address()), Length);
    At<unsigned char*>(machine, 0x8) = nameCell + 8;

    void* const resolved =
        ::nfs::lua::TableKeyLookup::Lookup(
            static_cast<::nfs::lua::TableStorage*>(At<void*>(At<void*>(machine, 0x10), 0x30)),
            reinterpret_cast<const ::nfs::lua::Value*>(nameCell));
    ::nfs::StoreWord(nameCell, 0x0u,
                     At<void*>(resolved, 0x0));
    At<void*>(nameCell, 0x4) = At<void*>(resolved, 0x4);

    const unsigned char* source = nameCell;
    if (At<unsigned>(nameCell, 0x0) == 0u) {
        source = &At<unsigned char>(At<void*>(machine, 0x10), 0x34);
    }

    const unsigned kind = At<unsigned>(boxCell, 0x0);
    if (kind == 5u || kind == 7u) {
        At<void*>(At<void*>(boxCell, 0x4), 0x8) =
            At<void*>(const_cast<unsigned char*>(source), 0x4);
    }

    At<unsigned char*>(machine, 0x8) = At<unsigned char*>(machine, 0x8) - 8;
    return 1;
}

// ---------------------------------------------------------------------------
// 0x005ABE00, 379 bytes, thiscall with one stack word and `ret 0x4`; the object
// is spilled and never read, so only the argument matters.
//
// Gives a node its element table. The request carries the node at +0x00 and the
// place the table is to be published at +0x04; the table is 0x28 entries of the
// node's own count, the entry at index +0x2C takes the node's +0x1C, and +0x24
// gets the address one entry past it.
//
// Nothing happens unless the node's own list still reaches the end held by the
// first of four function-local singletons -- the four calls that look like they
// take arguments take none: each is a guarded initialiser returning the address
// of its own object (0x0091DCE4, 0x0091DCB4, 0x0091DCD4, 0x0091DCC4), and the
// words pushed before it belong to the call that follows.
//
// The three registrations that follow the table all have the same shape: a pair
// built from the node, wrapped once, then handed to the singleton's method.
void NFS_THISCALL GrowNodeTable_5abe00(void* self, void* request) {
    static_cast<void>(self);

    void* node = At<void*>(request, 0x0);

    containers::OrderedTreeCursor reach;
    CodeAt<BuildReachFn>(0x0059c410u)(stl::protected_trees::RegisteredKeys(),
                                      &reach, &At<unsigned char>(node, 0x8));
    const auto* const end = stl::protected_trees::RegisteredKeys()->End();
    if (!reach.At(end)) {
        return;
    }

    void* const where = At<void*>(request, 0x4);
    void* const table = ::nfs::memory::runtime::Allocate(At<unsigned>(node, 0x28)
                                                     << 2);
    At<void*>(where, 0x0) = table;
    unsigned char* const cell = &At<unsigned char>(
        At<void*>(where, 0x0), At<unsigned>(node, 0x2c) * 4);
    At<unsigned>(cell, 0x0) = At<unsigned>(node, 0x1c);
    At<void*>(node, 0x24) = cell;

    containers::PairWords pair;
    unsigned char wrapped[8];
    unsigned char slot[8];
    pair.InitializeFrom(&At<unsigned char>(node, 0x8), &node);
    ::nfs::CodeAt<WrapFn>(0x00579080u)(wrapped, &pair);
    CodeAt<RegisterFn>(0x005aae30u)(stl::protected_trees::NodeTables(),
                                    slot, wrapped);

    containers::PairWords second;
    unsigned char secondWrapped[8];
    unsigned char secondSlot[8];
    second.InitializeFrom(&At<unsigned char>(node, 0x10), &At<unsigned char>(node, 0x8));
    ::nfs::CodeAt<WrapFn>(0x005790a0u)(secondWrapped, &second);
    CodeAt<RegisterFn>(0x005aaef0u)(stl::protected_trees::PendingUnsettlements(),
                                    secondSlot, secondWrapped);

    containers::PairWords third;
    unsigned char thirdWrapped[8];
    unsigned char thirdSlot[8];
    third.InitializeFrom(&At<unsigned char>(node, 0x14), &At<unsigned char>(node, 0x8));
    ::nfs::CodeAt<WrapFn>(0x005790a0u)(thirdWrapped, &third);
    CodeAt<RegisterFn>(0x005aaef0u)(stl::protected_trees::PendingSettlements(),
                                    thirdSlot, thirdWrapped);
}

// ---------------------------------------------------------------------------
// 0x005AC150 and 0x005AC230, 220 bytes each, thiscall with one stack word and
// `ret 0x4`; the object is spilled and never read.
//
// Near-twins: one walks the list held by the singleton at 0x005ABC50 and marks
// what it finds settled, the other walks 0x005ABCE0's and marks it unsettled.
// Everything else is the same body, so it is written once with the singleton
// and the mark as parameters.
//
// Both ask twice before writing. The outer list must still reach its end, and
// the node it yields carries at +0x04 the subject of the inner walk, which must
// reach its own end in turn; only then does the node behind the inner cursor
// get its +0x30 written. Either question answered no leaves everything alone.
template <decltype(stl::protected_trees::PendingSettlements)* OpenPendingTree, unsigned Mark>
void NFS_THISCALL MarkPendingNodes(void* self, void* subject) {
    static_cast<void>(self);

    ::nfs::containers::OrderedTreeCursor reach;
    CodeAt<BuildReachFn>(0x0059c3a0u)(OpenPendingTree(),
                                      &reach, &subject);
    const auto* const end = OpenPendingTree()->End();
    if (reach.At(end)) {
        return;
    }

    void* inner = At<void*>(reach.CurrentValue(), 0x4);

    ::nfs::containers::OrderedTreeCursor walk;
    CodeAt<BuildReachFn>(0x0059c330u)(stl::protected_trees::NodeTables(),
                                      &walk, &inner);
    const auto* const walkEnd = stl::protected_trees::NodeTables()->End();
    if (walk.At(walkEnd)) {
        return;
    }

    void* view[2];
    ::nfs::CodeAt<OpenViewFn>(0x005790c0u)(view, walk.CurrentValue());
    At<unsigned>(view[1], 0x30) = Mark;
}

}  // namespace nfs::protect

namespace nfs::lua::bindings {

int PushRuntimeInstanceResult(ValueStack* state, void* object) {
    return protect::PushNamedHandle<NFS_COPY_LOCATION(rdata_008A3A3C), 0x10u, false>(state, object);
}

int PushSimulationObjectResult(ValueStack* state, void* object) {
    return protect::PushNamedHandle<NFS_COPY_LOCATION(rdata_008A4750), 0x8u, true>(state, object);
}

}  // namespace nfs::lua::bindings

NFS_BIND_CODE(0x00618780, nfs::lua::bindings::PushRuntimeInstanceResult);
NFS_DIAGNOSTIC_CODE(0x00618780, nfs::lua::bindings::PushRuntimeInstanceResult);
NFS_BIND_CODE(0x00618850, nfs::lua::bindings::PushSimulationObjectResult);
NFS_DIAGNOSTIC_CODE(0x00618850, nfs::lua::bindings::PushSimulationObjectResult);
NFS_BIND_CODE(0x005abe00, nfs::protect::GrowNodeTable_5abe00);
NFS_DIAGNOSTIC_CODE(0x005abe00, nfs::protect::GrowNodeTable_5abe00);
NFS_BIND_CODE(0x005ac150, (nfs::protect::MarkPendingNodes<&nfs::stl::protected_trees::PendingSettlements, 1u>));
NFS_DIAGNOSTIC_CODE(0x005ac150, (nfs::protect::MarkPendingNodes<&nfs::stl::protected_trees::PendingSettlements, 1u>));
NFS_BIND_CODE(0x005ac230, (nfs::protect::MarkPendingNodes<&nfs::stl::protected_trees::PendingUnsettlements, 0u>));
NFS_DIAGNOSTIC_CODE(0x005ac230, (nfs::protect::MarkPendingNodes<&nfs::stl::protected_trees::PendingUnsettlements, 0u>));
