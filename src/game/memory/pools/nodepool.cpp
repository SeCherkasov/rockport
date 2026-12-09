#include "game/array/element_lifetime.h"
#include "core/original_data/location.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/scripts/fescript.h"
#include "game/frontend/storage/owning_list.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/storage/fixed_cell_pools.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"


// Two halves of one container: a pool of fixed-size elements kept in blocks,
// and a free list threaded through the elements of each block.
//
// A block is laid out the same way in all three families the game builds:
//
//   +0x00          vtable
//   +0x04          next block          } the links of the manager's list; the
//   +0x08          previous block      } constructor poisons both with ABADCAFE
//   +0x0C          Count elements of Width bytes each
//   +List          the free list -- vtable, count, head, tail
//   +List+0x10     how many elements have been handed out
//
// so that List is always 0x0C + Width * Count and the block is List + 0x14
// bytes long. Both numbers are static_asserted below rather than trusted: a
// slip in either would move the free list into the element array.
//
// The manager is the same four words the free list is: vtable at +0x00, block
// count at +0x04, first block at +0x08, last block at +0x0C. A node carries
// its next at +0x04 and its previous at +0x08 -- the layout stl/rangeops.cpp
// spells out for UnlinkAndPoison, which is this list's own remove.
//
// Element construction and destruction use the established guarded array
// iterators; their callbacks retain the original thiscall convention.

namespace nfs::stl {
// The established list operation unlinks and poisons a borrowed node.
void NFS_THISCALL UnlinkAndPoison(void* self, unsigned* node);
}  // namespace nfs::stl

namespace nfs::memory {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x005BD930 and two copies: the block destructor.
//
// The elements are the block's own storage, so the free list is emptied
// without giving anything back: each node is taken off the head, unhooked from
// both neighbours, poisoned, and the count walked down. Only then does the
// list object get its base vtable and its own destructor -- which finds it
// empty and does nothing -- and only then are the elements destroyed by the
// guarded vector destructor, in the same array the constructor built with
// 0x007C90A0.
//
// The loop is a do/while and not a for: when the count is not zero but the
// head is, the original re-reads the count and goes round again. It cannot
// happen while the two agree, and it is reproduced rather than tidied away.
//
// Every family supplies its established typed element destructor. The guarded
// array iterator owns traversal and partial cleanup.
template <auto Vtable, unsigned List, unsigned Width, unsigned Count,
          auto ElementDtor>
void NFS_THISCALL DestroyPoolBlock(void* self) {
    static_assert(List == 0xcu + Width * Count,
                  "the free list must sit right behind the element array");
    At<unsigned>(self, 0x0) = Vtable.Address();
    if (At<unsigned>(self, List + 0x4) != 0) {
        do {
            void* const node = At<void*>(self, List + 0x8);
            if (node != nullptr) {
                At<void*>(self, List + 0x8) = At<void*>(node, 0x4);
                if (node == At<void*>(self, List + 0xc)) {
                    At<void*>(self, List + 0xc) = At<void*>(node, 0x8);
                }
                if (void* const previous = At<void*>(node, 0x8)) {
                    At<void*>(previous, 0x4) = At<void*>(node, 0x4);
                }
                if (void* const next = At<void*>(node, 0x4)) {
                    At<void*>(next, 0x8) = At<void*>(node, 0x8);
                }
                ::nfs::StoreWord<unsigned>(node, 0x4, 0xabadcafeu);
                ::nfs::StoreWord<unsigned>(node, 0x8, 0xabadcafeu);
                --At<unsigned>(self, List + 0x4);
            }
        } while (At<unsigned>(self, List + 0x4) != 0);
    }
    At<unsigned>(self, List) = NFS_AT(rdata_008A2C14, 0x4);
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(
            static_cast<unsigned char*>(self) + List));
    ::nfs::array::DestroyElements(
        static_cast<unsigned char*>(self) + 0xc, Width,
        static_cast<int>(Count),
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(ElementDtor));
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2C14);
}

using UnlinkAndPoisonFn = decltype(::nfs::stl::UnlinkAndPoison);

// 0x005BFFE0 and two copies: hand out one element.
//
// The blocks are walked from the first until one is found whose free list is
// not empty. If none is, a new block is allocated, constructed, and hung on
// the front of the manager's list; the count at +0x04 goes up with it. Then
// the head of that block's free list is taken off and answered, and the
// block's handed-out counter goes up.
//
// When the allocation or the construction fails the original does not stop:
// it carries on with a null block and reads the free list head through it.
// That is reproduced -- the module is built with -fno-delete-null-pointer-
// checks for exactly this kind of path -- rather than guarded, because a guard
// would change which address the crash reports.
template <unsigned List, unsigned BlockSize, unsigned BlockCtor>
void* NFS_THISCALL AcquirePoolNode(void* self) {
    static_assert(BlockSize == List + 0x14u,
                  "a block is its free list plus the handed-out counter");
    static_assert(BlockCtor == 0x005bd710u || BlockCtor == 0x005c00a0u ||
                  BlockCtor == 0x005c02b0u, "unsupported frontend pool family");
    void* block = At<void*>(self, 0x8);
    while (block != nullptr && At<unsigned>(block, List + 0x4) == 0) {
        block = At<void*>(block, 0x4);
    }
    if (block == nullptr) {
        void* const raw = ::nfs::memory::runtime::Allocate(BlockSize);
        if (raw != nullptr) {
            if constexpr (BlockCtor == 0x005bd710u) {
                block = ::nfs::frontend::FEFixedCellBlock::Build(
                    static_cast<::nfs::frontend::FEFixedCellBlock*>(raw));
            } else if constexpr (BlockCtor == 0x005c00a0u) {
                block = ::nfs::frontend::FETrackCellBlock::Build(
                    static_cast<::nfs::frontend::FETrackCellBlock*>(raw));
            } else if constexpr (BlockCtor == 0x005c02b0u) {
                block = ::nfs::frontend::FEObjectCellBlock::Build(
                    static_cast<::nfs::frontend::FEObjectCellBlock*>(raw));
            }
        } else {
            block = nullptr;
        }
        if (block != nullptr) {
            void* const first = At<void*>(self, 0x8);
            At<void*>(block, 0x4) = first;
            if (first != nullptr) {
                At<void*>(first, 0x8) = block;
            }
            At<void*>(block, 0x8) = nullptr;
            void* const last = At<void*>(self, 0xc);
            At<void*>(self, 0x8) = block;
            if (last == nullptr) {
                At<void*>(self, 0xc) = block;
            }
            ++At<unsigned>(self, 0x4);
        }
    }
    unsigned* const node = At<unsigned*>(block, List + 0x8);
    if (node != nullptr) {
        ::nfs::Named<UnlinkAndPoisonFn>(&::nfs::stl::UnlinkAndPoison)(
            static_cast<unsigned char*>(block) + List, node);
    }
    ++At<unsigned>(block, List + 0x10);
    return node;
}

}  // namespace nfs::memory

// Width and Count are read from the two immediates the guarded vector
// destructor is handed, and cross-checked against the block constructor at
// 0x005BD710 and its two copies, which build the same array through 0x007C90A0
// with the same pair.
NFS_BIND_CODE(0x005bd930,
            nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2DEC, 0x2c), 0x200cu, 0x20u, 0x100u,
                                          &nfs::frontend::FEOwningListNode::RestoreFixedCellDispatchStorage>);
NFS_DIAGNOSTIC_CODE(0x005bd930,
            nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2DEC, 0x2c), 0x200cu, 0x20u, 0x100u,
                                          &nfs::frontend::FEOwningListNode::RestoreFixedCellDispatchStorage>);
NFS_BIND_CODE(0x005c04d0,
            nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0xc), 0x068cu, 0x34u, 0x20u,
                                          &nfs::frontend::FEScript::Destroy>);
NFS_DIAGNOSTIC_CODE(0x005c04d0,
            nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0xc), 0x068cu, 0x34u, 0x20u,
                                          &nfs::frontend::FEScript::Destroy>);
NFS_BIND_CODE(0x005c05d0,
            nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0x10), 0x060cu, 0x18u, 0x40u,
                                          &nfs::frontend::FEObjectCell::Destroy>);
NFS_DIAGNOSTIC_CODE(0x005c05d0,
            nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0x10), 0x060cu, 0x18u, 0x40u,
                                          &nfs::frontend::FEObjectCell::Destroy>);

NFS_BIND_CODE(0x005bffe0,
            nfs::memory::AcquirePoolNode<0x200cu, 0x2020u, 0x005bd710u>);
NFS_DIAGNOSTIC_CODE(0x005bffe0,
            nfs::memory::AcquirePoolNode<0x200cu, 0x2020u, 0x005bd710u>);
NFS_BIND_CODE(0x005c1c40,
            nfs::memory::AcquirePoolNode<0x068cu, 0x06a0u, 0x005c00a0u>);
NFS_DIAGNOSTIC_CODE(0x005c1c40,
            nfs::memory::AcquirePoolNode<0x068cu, 0x06a0u, 0x005c00a0u>);
NFS_BIND_CODE(0x005c1d00,
            nfs::memory::AcquirePoolNode<0x060cu, 0x0620u, 0x005c02b0u>);
NFS_DIAGNOSTIC_CODE(0x005c1d00,
            nfs::memory::AcquirePoolNode<0x060cu, 0x0620u, 0x005c02b0u>);

NFS_BIND_CODE(0x005bd910,
    nfs::memory::DeleteOwnedStorage<
        0x005bd910, &nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2DEC, 0x2c), 0x200cu, 0x20u, 0x100u, &nfs::frontend::FEOwningListNode::RestoreFixedCellDispatchStorage>>);
NFS_DIAGNOSTIC_CODE(0x005bd910,
    nfs::memory::DeleteOwnedStorage<
        0x005bd910, &nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2DEC, 0x2c), 0x200cu, 0x20u, 0x100u, &nfs::frontend::FEOwningListNode::RestoreFixedCellDispatchStorage>>);
NFS_BIND_CODE(0x005c04b0,
    nfs::memory::DeleteOwnedStorage<
        0x005c04b0, &nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0xc), 0x068cu, 0x34u, 0x20u, &nfs::frontend::FEScript::Destroy>>);
NFS_DIAGNOSTIC_CODE(0x005c04b0,
    nfs::memory::DeleteOwnedStorage<
        0x005c04b0, &nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0xc), 0x068cu, 0x34u, 0x20u, &nfs::frontend::FEScript::Destroy>>);
NFS_BIND_CODE(0x005c05b0,
    nfs::memory::DeleteOwnedStorage<
        0x005c05b0, &nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0x10), 0x060cu, 0x18u, 0x40u, &nfs::frontend::FEObjectCell::Destroy>>);
NFS_DIAGNOSTIC_CODE(0x005c05b0,
    nfs::memory::DeleteOwnedStorage<
        0x005c05b0, &nfs::memory::DestroyPoolBlock<NFS_COPY_LOCATION(rdata_008A2F30, 0x10), 0x060cu, 0x18u, 0x40u, &nfs::frontend::FEObjectCell::Destroy>>);
