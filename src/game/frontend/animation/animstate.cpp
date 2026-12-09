#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/engine/fengine.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/fe_code_list_box.h"
#include "game/frontend/legacy/class_008a2c70.h"
#include "game/frontend/legacy/class_008a2c68.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/legacy/fengine.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL VisitRowsUntilRefused_5b1560(void* self, void* visitor);
void NFS_THISCALL CollectMatch_5b1ce0(void* self, void* request);
}  // namespace nfs::frontend



// One object and the things hung off it, 0x005B6EF0..0x005B8830.
//
// The object is the one the game builds a frame of animated state in: it keeps
// four intrusive doubly-linked lists in itself (a count, a head and a cursor,
// three words in a row at four different bases), a pair of parallel grow-by-32
// arrays of keys and counters, and a component store reached through +0x2C
// whose layout the kind table at 0x005B13D0 measures out. What follows is the
// plumbing around all three: pushing and unlinking list nodes, appending to the
// arrays, writing a vector or a quaternion both into the store and into every
// record of every child that carries the matching kind byte, and one sweep that
// re-links a grid of 48-byte entries against a table of 24-byte ones.
//
// Several of the addresses these bodies reach are ours already and are called
// by name: OriginalAt on an address we have replaced would land on our own jump
// and come straight back here. Two of them are five-byte relays -- 0x00652AD0
// and 0x00652B10, and 0x00652B00 alongside them -- so the far end, 0x007C66D0
// and 0x007C7250, is used one hop early.

namespace nfs::math {
void ApplyTransformToPoint(float* result, const void* matrix,
                           const float* point);
float* NFS_THISCALL PublishQuaternionProduct(const void* self, float* result,
                                             const float* other);
template <unsigned Epsilon>
bool WithinEpsilon3(const float* a, const float* b);
}  // namespace nfs::math

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
unsigned HeapLargestFreeBlock(unsigned flags);
}  // namespace nfs::memory

namespace nfs::frontend {
unsigned NFS_STDCALL SizeForKind_5b13d0(unsigned kind);
}  // namespace nfs::frontend

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The C runtime's allocator and its release, reached one hop past the relays
// the originals call: 0x00652AD0, 0x00652B00 and 0x00652B10 all carry our own
// jump now.
inline void* CrtAlloc(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

inline void CrtFree(void* block) {
    ::nfs::memory::runtime::Release(block);
}

// 0x005B5B10 looks up a name in one of the object's two registries. It is
// spelled thiscall by the original -- every caller loads ecx with the registry
// base -- even though the body never reads ecx; the two stack arguments are the
// name and the list head, and it takes them off itself.
// 0x005B5B10. Three parameters and only two of them on the stack, because the
// body never reads ecx at all: `this` is written by every caller and looked
// at by none, which is why frontend/layoutgrid.cpp spells the same body
// NFS_STDCALL with two arguments. The two spellings put the same two words
// in the same two slots and clean the same eight bytes, so the calls below
// reach it unchanged.
//
// It is ours now -- nfs::frontend::FindByName_5b5b10 -- so the three call
// sites use CodeAt. They used to be OriginalAt, and the hook was left off
// 0x005B5B10 for exactly that reason; CodeAt is the answer the tree has
// since settled on, and `make abi` refuses OriginalAt on a replaced address.
using LookupFn = void* NFS_THISCALL(void*, const char*, void*);

}  // namespace

// Zero across an eight-field header. The two halves at +0x0C and +0x0E are
// words, the two at +0x1C and +0x1D bytes; the rest are whole words. MSVC put
// `this` in eax on the way in and left it there, so the answer is the object.
void* NFS_THISCALL Clear_5b6ef0(void* self) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned short>(self, 0xe) = 0;
    At<unsigned short>(self, 0xc) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned char>(self, 0x1c) = 0;
    At<unsigned char>(self, 0x1d) = 0;
    return self;
}

// Set the capacity of the word array at +0x0C to `count`, where +0x04 holds the
// capacity and +0x08 the number of words in use.
//
// Asking for nothing releases the block and clears all three fields; asking for
// what it already has does nothing but write the field back. Otherwise a block
// of count*4 bytes is taken, the old contents are moved into it and the old one
// is released. How much moves depends on which way the array is going: growing
// carries the old capacity across in whole words, shrinking carries exactly the
// new size in bytes. The original spells both out as `rep movs`.
void NFS_THISCALL Resize_5b6f20(void* self, unsigned count) {
    if (count == 0) {
        CrtFree(At<void*>(self, 0xc));
        At<unsigned>(self, 0x4) = 0;
        At<void*>(self, 0xc) = nullptr;
        At<unsigned>(self, 0x8) = 0;
        At<unsigned>(self, 0x4) = count;
        return;
    }

    const unsigned old = At<unsigned>(self, 0x4);
    if (count != old) {
        const unsigned bytes = count * 4u;
        void* const block = CrtAlloc(bytes);
        const unsigned moved = count < old ? bytes : old * 4u;
        if (moved != 0) {
            ::nfs::CopyBlock(block, At<void*>(self, 0xc), moved);
        }
        CrtFree(At<void*>(self, 0xc));
        At<void*>(self, 0xc) = block;
    }
    At<unsigned>(self, 0x4) = count;
}

// Append one word to that array, growing it by one when it is full. The answer
// is the slot it went into: the original leaves the old count in eax.
unsigned NFS_THISCALL Append_5b6fb0(void* self, unsigned value) {
    if (At<unsigned>(self, 0x8) == At<unsigned>(self, 0x4)) {
        Resize_5b6f20(self, At<unsigned>(self, 0x4) + 1u);
    }
    const unsigned index = At<unsigned>(self, 0x8);
    At<unsigned*>(self, 0xc)[index] = value;
    At<unsigned>(self, 0x8) = index + 1u;
    return index;
}

// Slot one of the table at 0x008A2C68. Every child of the argument is looked up
// in the pair of arrays this object keeps -- keys at +0x04, counters at +0x08,
// count at +0x0C, capacity at +0x10 -- and either its counter is raised or the
// key is added with a counter of one. Both arrays grow by thirty-two words at a
// time, and they grow together.
//
// The `index != 0xFFFFFFFF` the original spells out after a hit cannot fail:
// the index comes out of a loop bounded by the count. It is kept because it is
// there, and because falling through it lands on the append rather than on the
// raise.
bool NFS_THISCALL Tally_5b7020(void* self, void* subject) {
    auto* const tally = static_cast<Class_008A2C68*>(self);
    void* node = At<void*>(subject, 0x3c);
    while (node != nullptr) {
        const unsigned count = tally->field_c;
        void* const key = At<void*>(node, 0xc);

        unsigned index = 0;
        bool hit = false;
        if (count != 0) {
            void** slot = At<void**>(self, 0x4);
            for (;;) {
                if (*slot == key) {
                    hit = true;
                    break;
                }
                ++index;
                ++slot;
                if (index >= tally->field_c) {
                    break;
                }
            }
        }

        if (hit && index != 0xffffffffu) {
            ++At<unsigned*>(self, 0x8)[index];
        } else {
            const unsigned capacity = tally->field_10;
            if (count == capacity) {
                const unsigned bytes = capacity * 4u;

                void* const keys = CrtAlloc((capacity + 0x20u) * 4u);
                if (bytes != 0) {
                    ::nfs::CopyBlock(keys, At<void*>(self, 0x4), bytes);
                }
                CrtFree(At<void*>(self, 0x4));
                ::nfs::StoreWord<void*>(self, 0x4, keys);

                void* const counters = CrtAlloc((capacity + 0x20u) * 4u);
                if (bytes != 0) {
                    ::nfs::CopyBlock(counters, At<void*>(self, 0x8), bytes);
                }
                CrtFree(At<void*>(self, 0x8));
                ::nfs::StoreWord<void*>(self, 0x8, counters);

                tally->field_10 = tally->field_10 + 0x20u;
            }
            At<void**>(self, 0x4)[tally->field_c] = At<void*>(node, 0xc);
            At<unsigned*>(self, 0x8)[tally->field_c] = 1;
            ++tally->field_c;
        }

        node = At<void*>(node, 0x4);
    }
    return true;
}

// Slot three of the same table. For every child of the argument, the record
// whose first word matches the child's +0x0C gets the argument appended to the
// word array inside it. The records are sixteen bytes apart and the array in
// them is laid out the way Append_5b6fb0 expects, which is why the original's
// inlined copy of that append is written here as the call.
bool NFS_THISCALL AppendToMatching_5b7140(void* self, void* subject) {
    auto* const lists = static_cast<Class_008A2C70*>(self);
    void* node = At<void*>(subject, 0x3c);
    while (node != nullptr) {
        const unsigned count = lists->field_8;
        if (count != 0) {
            unsigned char* const base = lists->field_4;
            void* const key = At<void*>(node, 0xc);
            unsigned index = 0;
            unsigned char* record = base;
            for (;;) {
                if (At<void*>(record, 0x0) == key) {
                    Append_5b6fb0(base + index * 0x10u,
                                  reinterpret_cast<unsigned>(subject));
                    break;
                }
                ++index;
                record += 0x10;
                if (index >= count) {
                    break;
                }
            }
        }
        node = At<void*>(node, 0x4);
    }
    return true;
}

// The intrusive list push, four times over four bases. The three words are the
// count at Base, the head at Base+4 and the cursor at Base+8; a node carries
// its successor at +0x04 and its predecessor at +0x08.
//
// The node goes in front of the cursor when there is one and at the head when
// there is not, and the cursor moves onto it either way -- the original tests
// the cursor against the value it read on the way in, which nothing between has
// changed, so the test always passes. It is written out because it is what runs.
template <unsigned Base>
void* NFS_THISCALL ListPush(void* self, void* node) {
    void* const cursor = At<void*>(self, Base + 8);
    if (node != nullptr) {
        if (cursor != nullptr) {
            void* const after = At<void*>(cursor, 0x4);
            At<void*>(node, 0x4) = after;
            if (after != nullptr) {
                At<void*>(after, 0x8) = node;
            }
            At<void*>(node, 0x8) = cursor;
            At<void*>(cursor, 0x4) = node;
        } else {
            void* const head = At<void*>(self, Base + 4);
            At<void*>(node, 0x4) = head;
            if (head != nullptr) {
                At<void*>(head, 0x8) = node;
            }
            At<void*>(node, 0x8) = nullptr;
            At<void*>(self, Base + 4) = node;
        }
        if (At<void*>(self, Base + 8) == cursor) {
            At<void*>(self, Base + 8) = node;
        }
        ++At<unsigned>(self, Base);
    }
    return node;
}

// The unlink that goes with it. Both link words of the removed node are left
// holding 0xABADCAFE rather than null: a node that is walked after it has been
// taken out is meant to fault on a recognisable address instead of quietly
// reading zero.
template <unsigned Base>
void* NFS_THISCALL ListRemove(void* self, void* node) {
    if (node == nullptr) {
        return node;
    }
    if (node == At<void*>(self, Base + 4)) {
        At<void*>(self, Base + 4) = At<void*>(node, 0x4);
    }
    if (node == At<void*>(self, Base + 8)) {
        At<void*>(self, Base + 8) = At<void*>(node, 0x8);
    }
    void* const before = At<void*>(node, 0x8);
    if (before != nullptr) {
        At<void*>(before, 0x4) = At<void*>(node, 0x4);
    }
    void* const after = At<void*>(node, 0x4);
    if (after != nullptr) {
        At<void*>(after, 0x8) = At<void*>(node, 0x8);
    }
    At<unsigned>(node, 0x4) = 0xabadcafeu;
    At<unsigned>(node, 0x8) = 0xabadcafeu;
    --At<unsigned>(self, Base);
    return node;
}

// The push at base 0x18 with a second pass behind it: every node in the list
// gets the running sum of the sizes at +0x18 of the nodes before it written to
// its +0x1C, so the list doubles as a laid-out block. The walk runs even when
// nothing was pushed, and it ends with eax at zero because that is how it fell
// out of the loop -- the original answers nothing else.
void* NFS_THISCALL FETypeNode_AppendField(void* self, void* node) {
    ListPush<0x18>(self, node);

    void* walk = At<void*>(self, 0x1c);
    unsigned offset = 0;
    while (walk != nullptr) {
        const unsigned size = At<unsigned>(walk, 0x18);
        At<unsigned>(walk, 0x1c) = offset;
        walk = At<void*>(walk, 0x4);
        offset += size;
    }
    return nullptr;
}


// Put one item through a transform and queue it if it landed in front of the
// plane at 0x00890968.
//
// The point handed to the transform is the item's own centre at +0x10..+0x18
// added to the offset at +0x1C..+0x24 of the description at +0x2C. The tag goes
// into the item as a word whichever way the test comes out; only the queueing
// is conditional, and the pair that goes on the queue at +0x110 is the item and
// the depth the transform answered with.
//
// The original branches on `fnstsw` and `test ah,0x41` with `jnp`, which takes
// the queueing arm for greater and for unordered alike. Spelling the condition
// as `!(depth <= plane)` keeps both.
void NFS_THISCALL PlaceAndQueue_5b7690(void* self, void* item,
                                       const void* transform, int tag) {
    auto* const obj = static_cast<::nfs::frontend::FEngine*>(self);
    const void* const described = At<const void*>(item, 0x2c);
    if (At<const void*>(described, 0xc) == nullptr) {
        return;
    }

    float point[3];
    float placed[3];
    placed[2] = 0.0f;
    point[0] = At<float>(described, 0x10) + At<float>(described, 0x1c);
    point[1] = At<float>(described, 0x14) + At<float>(described, 0x20);
    point[2] = At<float>(described, 0x18) + At<float>(described, 0x24);
    math::ApplyTransformToPoint(placed, transform, point);

    At<short>(item, 0x20) = static_cast<short>(tag);

    if (!(placed[2] <= Global<const float>(NFS_AT(sharedFloatZero)))) {
        unsigned char* const queue = static_cast<unsigned char*>(self) + 0x110;
        const unsigned count = obj->field_10c;
        *reinterpret_cast<void**>(queue + count * 8u) = item;
        const unsigned again = obj->field_10c;
        *reinterpret_cast<float*>(queue + again * 8u + 4u) = placed[2];
        obj->field_10c = again + 1u;
    }
}

// Whether every node of the list at +0xE0 accepts the visitor. The first
// refusal is the answer; an empty list accepts.
bool NFS_THISCALL AllAccept_5b7740(void* self, void* visitor) {
    void* node = At<void*>(self, 0xe0);
    while (node != nullptr) {
        if (::nfs::Named<unsigned char NFS_THISCALL(void*, void*)>(&::nfs::frontend::VisitRowsUntilRefused_5b1560)(
                node, visitor) == 0) {
            return false;
        }
        node = At<void*>(node, 0x4);
    }
    return true;
}

// Which of the four fixed codes came in, and what each of them tells its
// controller. The second argument is never read.
//
// Two copies, 0x005B7A70 and 0x005BBB90, the same 111 bytes apart from the one
// call target: the first uses the external controller; the second moves
// the FECodeListBox window directly.

template <unsigned Controller>
bool NFS_STDCALL CommandToController(void* target, int unused, unsigned code) {
    static_cast<void>(unused);
    const auto tell = [target](int first, int second) {
        if constexpr (Controller == 0x005b9c80u) {
            static_cast<FECodeListBox*>(target)->MoveWindow(first, second);
        } else {
            CodeAt<void NFS_THISCALL(void*, int, int)>(Controller)(
                target, first, second);
        }
    };

    if (code == 0xe10814a6u) {
        tell(0, 1);
        return true;
    }
    if (code == 0x030471acu) {
        tell(1, 0);
        return true;
    }
    if (code == 0xe10c4af9u) {
        tell(-1, 0);
        return true;
    }
    if (code == 0xfb814f13u) {
        tell(0, -1);
        return true;
    }
    return false;
}

// The name is looked for in the first registry and, failing that, in the
// second; the binding found there then has to appear as the target of a node in
// the list at +0x4128 whose flag byte at +0x14 has bit zero raised.
bool NFS_THISCALL HasEnabledBinding_5b7ae0(void* self, const char* name) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    void* found = ::nfs::CodeAt<LookupFn>(0x005b5b10u)(base + 0xd8, name,
                                                   At<void*>(self, 0xe0));
    if (found == nullptr) {
        found = ::nfs::CodeAt<LookupFn>(0x005b5b10u)(base + 0xe8, name,
                                                 At<void*>(self, 0xf0));
        if (found == nullptr) {
            return false;
        }
    }

    void* node = At<void*>(self, 0x4128);
    while (node != nullptr) {
        if (At<void*>(node, 0x1c) == found &&
            (At<unsigned char>(node, 0x14) & 1u) != 0) {
            return true;
        }
        node = At<void*>(node, 0x4);
    }
    return false;
}

// The same question against the first registry alone and with no flag to pass:
// being on the list at +0x4128 at all is enough.
bool NFS_THISCALL HasBinding_5b7b50(void* self, const char* name) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    void* const found = ::nfs::CodeAt<LookupFn>(0x005b5b10u)(base + 0xd8, name,
                                                         At<void*>(self, 0xe0));
    if (found == nullptr) {
        return false;
    }

    void* node = At<void*>(self, 0x4128);
    while (node != nullptr) {
        if (At<void*>(node, 0x1c) == found) {
            return true;
        }
        node = At<void*>(node, 0x4);
    }
    return false;
}

// Sixty-four words of scratch at +0x514C back to zero. The original does it
// with `rep stos`, which is what the builtin stands for here.
void NFS_THISCALL ClearScratch_5b7b90(void* self) {
    __builtin_memset(static_cast<unsigned char*>(self) + 0x514c, 0, 0x100);
}

// A general-heap allocation that asks for the pool named by the word at
// 0x008F578C, but only if that pool still has room for the request and sixty-
// four bytes on top; otherwise pool zero. The comparison is signed in the
// original, which matters when the pool answers with something above 2GB.
//
// Both ends of it are ours, so both are called by name.
void* AllocInRoomiestPool_5b7bf0(unsigned size) {
    unsigned pool = 0;
    const unsigned preferred = NFS_OBJ(data_008F578C);
    if (preferred != 0xffffffffu) {
        if (static_cast<int>(memory::HeapLargestFreeBlock(preferred)) >
            static_cast<int>(size + 0x40u)) {
            pool = NFS_OBJ(data_008F578C);
        }
    }
    return memory::HeapAlloc(size, (pool & 0xfu) | 0x400u);
}


// Nineteen words back to zero and one to 1.0f. The one that is not zero is the
// scale at +0x34; the object comes back in eax the way MSVC left it there.
void* NFS_THISCALL Reset_5b8430(void* self) {
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0x3f800000u;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x48) = 0;
    At<unsigned>(self, 0x44) = 0;
    At<unsigned>(self, 0x50) = 0;
    At<unsigned>(self, 0x4c) = 0;
    return self;
}

// The vector deleting destructor. Bit one of the flag says the object is the
// first element of an array whose count sits in the word in front of it, and
// then the run is taken down through the helper at 0x007C8F50 with a
// sixteen-byte stride and 0x005B1AB0 as the element destructor -- an address
// that carries our own do-nothing body now, which is why it is passed as a
// number rather than reached. Bit zero says the block goes back to the C
// runtime afterwards. The answer is whichever address was freed, or would have
// been.
void* NFS_THISCALL Destroy_5b84c0(void* self, unsigned flags) {
    if ((flags & 2u) != 0) {
        unsigned char* const block = static_cast<unsigned char*>(self) - 4;
        const int count = At<int>(block, 0x0);
        ::nfs::array::DestroyElements(self,
            0x10, count, reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005b1ab0)));
        if ((flags & 1u) != 0) {
            CrtFree(block);
        }
        return block;
    }
    if ((flags & 1u) != 0) {
        CrtFree(self);
    }
    return self;
}

// Slot six of the table at 0x008A2CA4. An item that carries bit 0x20000 at
// +0x1C is passed on to the handler at 0x005B1CE0, reached through the object
// at +0x04; anything else is dropped. True either way.
bool NFS_THISCALL ForwardIfMarked_5b85f0(void* self, void* item) {
    if ((At<unsigned>(item, 0x1c) & 0x20000u) != 0) {
        ::nfs::Named<void NFS_THISCALL(void*, void*)>(&::nfs::frontend::CollectMatch_5b1ce0)(
            At<void*>(self, 0x4), item);
    }
    return true;
}

// Re-link a grid against the table behind it.
//
// The grid at +0x90 holds [0x64] rows of [0x60] entries, forty-eight bytes
// each, and the cursor into it is the pair of words at +0x88 and +0x8C, which
// this reset to zero on the way in. Each entry carries an index at +0x14 into
// the twenty-four-byte table reached through the object's own +0x08; an entry
// that has one copies that record's +0x10 and +0x14 down to its own +0x0C and
// +0x10, and an entry with -1 takes zeroes and keeps the -1.
//
// The walk is rows times columns iterations of a cursor that wraps on both
// axes, so it comes back to where it started. The table pointer comes out of
// `this`; everything else out of the argument. The argument is what the
// original leaves in eax.
void* NFS_THISCALL ResourceConnector_ConnectListBoxResources(void* self, void* grid) {
    const unsigned columns = At<unsigned>(grid, 0x60);
    At<unsigned>(grid, 0x88) = 0;
    At<unsigned>(grid, 0x8c) = 0;

    unsigned rows = At<unsigned>(grid, 0x64);
    if (rows == 0) {
        return grid;
    }

    do {
        unsigned remaining = columns;
        if (remaining != 0) {
            do {
                const unsigned stride = At<unsigned>(grid, 0x60);
                const unsigned offset =
                    At<unsigned>(grid, 0x8c) * stride + At<unsigned>(grid, 0x88);
                unsigned char* const entry =
                    At<unsigned char*>(grid, 0x90) + offset * 48u;

                const int link = At<int>(entry, 0x14);
                if (link != -1) {
                    unsigned char* const record =
                        At<unsigned char*>(At<void*>(self, 0x8), 0x0) +
                        static_cast<unsigned>(link) * 24u;
                    At<unsigned>(entry, 0xc) = At<unsigned>(record, 0x10);
                    At<unsigned>(entry, 0x10) = At<unsigned>(record, 0x14);
                    At<int>(entry, 0x14) = link;
                } else {
                    At<unsigned>(entry, 0xc) = 0;
                    At<unsigned>(entry, 0x10) = 0;
                    At<int>(entry, 0x14) = -1;
                }

                const unsigned column = At<unsigned>(grid, 0x88) + 1u;
                At<unsigned>(grid, 0x88) = column;
                if (column >= At<unsigned>(grid, 0x60)) {
                    const unsigned row = At<unsigned>(grid, 0x8c) + 1u;
                    At<unsigned>(grid, 0x88) = 0;
                    At<unsigned>(grid, 0x8c) = row;
                    if (row >= At<unsigned>(grid, 0x64)) {
                        At<unsigned>(grid, 0x8c) = 0;
                    }
                }
            } while (--remaining != 0);
        }
    } while (--rows != 0);

    return grid;
}

// Thirteen addresses of this run were once left to the original: six that
// code of ours reached by address, one behind a jump table, four with an SEH
// frame, one through a variadic reporter and one taking an argument in ebx.
// All thirteen are replaced since, each where its subsystem put it:
// 0x005B73F0 (frontend/fenghelpers2.cpp), 0x005B7580 (frontend/layoutgrid.cpp),
// 0x005B7880 (frontend/requestlink.cpp), 0x005B7BB0 (frontend/pushtext.cpp),
// 0x005B7EE0 (this file), 0x005B8390 (frontend/construct.cpp), 0x005B7C30
// (frontend/differencetracks.cpp), 0x005B7420 (frontend/fitcells.cpp),
// 0x005B8510, 0x005B85A0 and 0x005B87E0 (frontend/fepackage.cpp), 0x005B79B0
// (frontend/fengine.cpp) and 0x005B6FE0 (frontend/fengwordarrays.cpp).

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b6ef0, nfs::frontend::Clear_5b6ef0);
NFS_DIAGNOSTIC_CODE(0x005b6ef0, nfs::frontend::Clear_5b6ef0);
NFS_BIND_CODE(0x005b6f20, nfs::frontend::Resize_5b6f20);
NFS_DIAGNOSTIC_CODE(0x005b6f20, nfs::frontend::Resize_5b6f20);
NFS_BIND_CODE(0x005b6fb0, nfs::frontend::Append_5b6fb0);
NFS_DIAGNOSTIC_CODE(0x005b6fb0, nfs::frontend::Append_5b6fb0);
NFS_BIND_CODE(0x005b7020, nfs::frontend::Tally_5b7020);
NFS_DIAGNOSTIC_CODE(0x005b7020, nfs::frontend::Tally_5b7020);
NFS_BIND_CODE(0x005b7140, nfs::frontend::AppendToMatching_5b7140);
NFS_DIAGNOSTIC_CODE(0x005b7140, nfs::frontend::AppendToMatching_5b7140);
NFS_BIND_CODE(0x005b7300, nfs::frontend::FETypeNode_AppendField);
NFS_DIAGNOSTIC_CODE(0x005b7300, nfs::frontend::FETypeNode_AppendField);
NFS_BIND_CODE(0x005b7380, nfs::frontend::ListPush<0x4>);
NFS_DIAGNOSTIC_CODE(0x005b7380, nfs::frontend::ListPush<0x4>);
NFS_BIND_CODE(0x005b7690, nfs::frontend::PlaceAndQueue_5b7690);
NFS_DIAGNOSTIC_CODE(0x005b7690, nfs::frontend::PlaceAndQueue_5b7690);
NFS_BIND_CODE(0x005b7740, nfs::frontend::AllAccept_5b7740);
NFS_DIAGNOSTIC_CODE(0x005b7740, nfs::frontend::AllAccept_5b7740);
NFS_BIND_CODE(0x005b7a70, nfs::frontend::CommandToController<0x005b61b0u>);
NFS_DIAGNOSTIC_CODE(0x005b7a70, nfs::frontend::CommandToController<0x005b61b0u>);
NFS_BIND_CODE(0x005bbb90, nfs::frontend::CommandToController<0x005b9c80u>);
NFS_DIAGNOSTIC_CODE(0x005bbb90, nfs::frontend::CommandToController<0x005b9c80u>);
NFS_BIND_CODE(0x005b7ae0, nfs::frontend::HasEnabledBinding_5b7ae0);
NFS_DIAGNOSTIC_CODE(0x005b7ae0, nfs::frontend::HasEnabledBinding_5b7ae0);
NFS_BIND_CODE(0x005b7b50, nfs::frontend::HasBinding_5b7b50);
NFS_DIAGNOSTIC_CODE(0x005b7b50, nfs::frontend::HasBinding_5b7b50);
NFS_BIND_CODE(0x005b7b90, nfs::frontend::ClearScratch_5b7b90);
NFS_DIAGNOSTIC_CODE(0x005b7b90, nfs::frontend::ClearScratch_5b7b90);
NFS_BIND_CODE(0x005b7bf0, nfs::frontend::AllocInRoomiestPool_5b7bf0);
NFS_DIAGNOSTIC_CODE(0x005b7bf0, nfs::frontend::AllocInRoomiestPool_5b7bf0);
NFS_BIND_CODE(0x005b0e10, nfs::frontend::AllocInRoomiestPool_5b7bf0);
NFS_DIAGNOSTIC_CODE(0x005b0e10, nfs::frontend::AllocInRoomiestPool_5b7bf0);
NFS_BIND_CODE(0x005b8430, nfs::frontend::Reset_5b8430);
NFS_DIAGNOSTIC_CODE(0x005b8430, nfs::frontend::Reset_5b8430);
NFS_BIND_CODE(0x005b84c0, nfs::frontend::Destroy_5b84c0);
NFS_DIAGNOSTIC_CODE(0x005b84c0, nfs::frontend::Destroy_5b84c0);
NFS_BIND_CODE(0x005b85f0, nfs::frontend::ForwardIfMarked_5b85f0);
NFS_DIAGNOSTIC_CODE(0x005b85f0, nfs::frontend::ForwardIfMarked_5b85f0);
NFS_BIND_CODE(0x005b86e0, nfs::frontend::ResourceConnector_ConnectListBoxResources);
NFS_DIAGNOSTIC_CODE(0x005b86e0, nfs::frontend::ResourceConnector_ConnectListBoxResources);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x005bc1b0, nfs::frontend::Reset_5b8430);
NFS_DIAGNOSTIC_CODE(0x005bc1b0, nfs::frontend::Reset_5b8430);
