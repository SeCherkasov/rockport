#include "game/containers/linked_list.h"
#include "game/sim/scheduler.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL ListClear_5e5c10(void* self);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Nine places where MSVC 7.1 wrote std::list::insert or push_back out inside
// the body that calls it, so that no instantiation of the template at
// stl/listinsert.cpp stands at these addresses. What they have in common is
// the four lines the template already carries:
//
//     _Nodeptr _S = _Buynode(_W, _Prevnode(_W), _V);
//     _Incsize(1);
//     _Prevnode(_W) = _S;
//     _Nextnode(_Prevnode(_S)) = _S;
//
// and what tells them apart is the pair of addresses each uses, where the
// list itself sits, which node the value goes in front of, and how the value
// arrives. That last one is read off the third argument of the node maker:
// where the original pushes the address of its own argument slot, the value
// came by value and the node copies the word out of the frame; where it
// pushes the argument itself, the argument is already the pointer the node
// maker wants. Both forms are below and they are not interchangeable -- one
// more or one less dereference either copies the wrong word or copies a
// pointer where an object belongs.
//
// These entries use the shared ring owner, with distinct policies for the
// one-word and STL-tagged four-word node allocations.

namespace nfs::stl {
namespace {

using Links = containers::RingLinks;
using Head = containers::NodeList;

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void** VtableOf(void* self) {
    return *reinterpret_cast<void***>(self);
}

// 0x005D59F0 -- UTL::COM::Object::_IList::Find, thiscall, one stack
// argument, `ret 0x4`. Not ours.
using FindFn = void* NFS_THISCALL(void* self, unsigned key);
// The ordering key of an element, slot 0x0C of its own table.
using RankFn = int NFS_THISCALL(void* self);

struct WordNode {
    static Links* Buynode(Head*, Links* next, Links* previous, const void* value) {
        auto* const node = Head::CreateValueNode(next, previous, value);
        return node != nullptr ? &node->links : nullptr;
    }
    static void Incsize(Head* self, unsigned count) { self->AddSize(count); }
};

struct TaggedNode : WordNode {
    static Links* Buynode(Head*, Links* next, Links* previous, const void* value) {
        return static_cast<Links*>(Head::CreateTaggedValueNode(next, previous, value));
    }
};

}  // namespace

// 0x00647D90 -- the list hangs off +0x10 of the owner and the value comes by
// value, so the node copies the word out of the argument slot.
unsigned __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")))
NFS_THISCALL PushBackFieldList_647d90(sim::Scheduler* owner, sim::Schedule* value) {
    sim::SchedulerWorkerList* const list =
        static_cast<volatile sim::Scheduler*>(owner)->taskList;
    return list->Append(&value);
}

// 0x007122C0 -- push_front: the sentinel's own next is the place, and the
// argument is already the pointer the node maker wants.
void NFS_THISCALL PushFront_7122c0(void* self, const void* value) {
    Head* const list = static_cast<Head*>(self);
    list->InsertBefore<WordNode>(static_cast<Links*>(list->head->next), value);
}

// 0x005D76C0 -- the list is the sub-object at +0x64 and the argument is the
// pointer again.
void NFS_THISCALL PushBackInner_5d76c0(void* owner, const void* value) {
    Head* const list =
        reinterpret_cast<Head*>(static_cast<unsigned char*>(owner) + 0x64u);
    list->InsertBefore<TaggedNode>(list->head, value);
}

// 0x00683610 -- insert(where, value), answering the iterator MSVC returns
// through the hidden first argument. The value comes by value.
void** NFS_THISCALL InsertReturning_683610(void* self, void** result,
                                           void* where, void* value) {
    Head* const list = static_cast<Head*>(self);
    Links* const at = static_cast<Links*>(where);
    list->InsertBefore<WordNode>(at, &value);
    *result = at->previous;
    return result;
}

// 0x00683DF0 -- ordered insert: the list is walked until an element whose
// slot 0x0C answers strictly above the newcomer's, and the newcomer goes in
// front of that one; a walk that reaches the end puts it before the
// sentinel, which is the back. The value is the argument word and the node
// takes the address of its slot.
void NFS_THISCALL InsertOrdered_683df0(void* self, void* value) {
    Head* const list = static_cast<Head*>(self);
    const int rank = reinterpret_cast<RankFn*>(VtableOf(value)[3])(value);

    auto* at = static_cast<Links*>(list->head->next);
    while (at != list->head) {
        void* const element = At<void*>(at, 0x8u);
        if (reinterpret_cast<RankFn*>(VtableOf(element)[3])(element) > rank) {
            break;
        }
        at = static_cast<Links*>(at->next);
    }
    list->InsertBefore<WordNode>(at, &value);
}

// 0x006846A0: THIS2, full maker reply, RET8; true key E4 is overwritten.
// The node receives the address of that formal, retaining alias/order effects.
void* NFS_THISCALL MakeAndAppend_6846a0([[maybe_unused]] void* self,
                                        [[maybe_unused]] unsigned key,
                                        [[maybe_unused]] void* argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0xa1\n\t"  // 0x006846A0: mov eax, dword ptr [0x92c660]
        ".long " NFS_ASM_AT(bss_0092C660, +0x0, 0x0092c660) "\n\t"
        ".byte 0x85,0xc0\n\t"  // 0x006846A5: test eax, eax
        ".byte 0x53\n\t"  // 0x006846A7: push ebx
        ".byte 0x55\n\t"  // 0x006846A8: push ebp
        ".byte 0x56\n\t"  // 0x006846A9: push esi
        ".byte 0x57\n\t"  // 0x006846AA: push edi
        ".byte 0x8b,0xe9\n\t"  // 0x006846AB: mov ebp, ecx
        ".byte 0x74,0x0f\n\t"  // 0x006846AD: je 0x6846be
        ".byte 0x8b,0x4c,0x24,0x14\n\t"  // 0x006846AF: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x39,0x08\n\t"  // 0x006846B3: cmp dword ptr [eax], ecx
        ".byte 0x74,0x41\n\t"  // 0x006846B5: je 0x6846f8
        ".byte 0x8b,0x40,0x08\n\t"  // 0x006846B7: mov eax, dword ptr [eax + 8]
        ".byte 0x85,0xc0\n\t"  // 0x006846BA: test eax, eax
        ".byte 0x75,0xf5\n\t"  // 0x006846BC: jne 0x6846b3
        ".byte 0x33,0xdb\n\t"  // 0x006846BE: xor ebx, ebx
        ".byte 0x85,0xdb\n\t"  // 0x006846C0: test ebx, ebx
        ".byte 0x89,0x5c,0x24,0x14\n\t"  // 0x006846C2: mov dword ptr [esp + 0x14], ebx
        ".byte 0x74,0x27\n\t"  // 0x006846C6: je 0x6846ef
        ".byte 0x8b,0x75,0x04\n\t"  // 0x006846C8: mov esi, dword ptr [ebp + 4]
        ".byte 0x8b,0x46,0x04\n\t"  // 0x006846CB: mov eax, dword ptr [esi + 4]
        ".byte 0x8d,0x54,0x24,0x14\n\t"  // 0x006846CE: lea edx, [esp + 0x14]
        ".byte 0x52\n\t"  // 0x006846D2: push edx
        ".byte 0x50\n\t"  // 0x006846D3: push eax
        ".byte 0x56\n\t"  // 0x006846D4: push esi
        ".byte 0x8b,0xcd\n\t"  // 0x006846D5: mov ecx, ebp
        ".byte 0xe8\n\t"  // 0x006846D7: call 0x675950
        ".long " NFS_ASM_CODE(6773072) " - . - 4\n\t"
        ".byte 0x6a,0x01\n\t"  // 0x006846DC: push 1
        ".byte 0x8b,0xcd\n\t"  // 0x006846DE: mov ecx, ebp
        ".byte 0x8b,0xf8\n\t"  // 0x006846E0: mov edi, eax
        ".byte 0xe8\n\t"  // 0x006846E2: call 0x682140
        ".long " NFS_ASM_CODE(6824256) " - . - 4\n\t"
        ".byte 0x89,0x7e,0x04\n\t"  // 0x006846E7: mov dword ptr [esi + 4], edi
        ".byte 0x8b,0x4f,0x04\n\t"  // 0x006846EA: mov ecx, dword ptr [edi + 4]
        ".byte 0x89,0x39\n\t"  // 0x006846ED: mov dword ptr [ecx], edi
        ".byte 0x5f\n\t"  // 0x006846EF: pop edi
        ".byte 0x5e\n\t"  // 0x006846F0: pop esi
        ".byte 0x5d\n\t"  // 0x006846F1: pop ebp
        ".byte 0x8b,0xc3\n\t"  // 0x006846F2: mov eax, ebx
        ".byte 0x5b\n\t"  // 0x006846F4: pop ebx
        ".byte 0xc2,0x08,0x00\n\t"  // 0x006846F5: ret 8
        ".byte 0x8b,0x4c,0x24,0x18\n\t"  // 0x006846F8: mov ecx, dword ptr [esp + 0x18]
        ".byte 0x51\n\t"  // 0x006846FC: push ecx
        ".byte 0xff,0x50,0x04\n\t"  // 0x006846FD: call dword ptr [eax + 4]
        ".byte 0x83,0xc4,0x04\n\t"  // 0x00684700: add esp, 4
        ".byte 0x8b,0xd8\n\t"  // 0x00684703: mov ebx, eax
        ".byte 0xeb,0xb9\n\t"  // 0x00684705: jmp 0x6846c0
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "memory", "cc", "st", "st(1)",
                "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00712B70 -- append unless the list already carries the same word. The
// list hangs off +0x04 of the owner and a null there is the whole body's
// refusal.
void NFS_THISCALL AppendUnique_712b70(void* owner, void* value) {
    Head* const list = At<Head*>(owner, 0x4u);
    if (list == nullptr) {
        return;
    }
    for (auto* at = static_cast<Links*>(list->head->next); at != list->head;
         at = static_cast<Links*>(at->next)) {
        if (At<void*>(at, 0x8u) == value) {
            return;
        }
    }
    list->InsertBefore<WordNode>(list->head, &value);
}

// 0x005F50C0 -- the list at +0x2A4 is emptied by 0x005E5C10 and then filled
// from an array of count words, each element's own address handed to the
// node maker.
void NFS_THISCALL AppendRange_5f50c0(void* owner, unsigned char* first,
                                     unsigned count) {
    using ClearFn = void NFS_THISCALL(void* self);

    Head* const list =
        reinterpret_cast<Head*>(static_cast<unsigned char*>(owner) + 0x2a4u);
    ::nfs::Named<ClearFn>(&::nfs::stl::ListClear_5e5c10)(list);
    for (unsigned left = count; left != 0u; --left) {
        list->InsertBefore<WordNode>(list->head, first);
        first += 4u;
    }
}

// 0x004399C0 -- what the argument's own list finds under 0x004040E0 goes on
// the back of the list at +0x58 of the owner; nothing found, nothing linked.
void NFS_THISCALL AppendFound_4399c0(void* owner, void* source) {
    void* const found = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(source, 0x4u), CodeAddress(0x004040e0u));
    if (found == nullptr) {
        return;
    }
    Head* const list =
        reinterpret_cast<Head*>(static_cast<unsigned char*>(owner) + 0x58u);
    list->InsertBefore<WordNode>(list->head, &found);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00647d90, nfs::stl::PushBackFieldList_647d90);
NFS_DIAGNOSTIC_CODE(0x00647d90, nfs::stl::PushBackFieldList_647d90);
NFS_BIND_CODE(0x007122c0, nfs::stl::PushFront_7122c0);
NFS_DIAGNOSTIC_CODE(0x007122c0, nfs::stl::PushFront_7122c0);
NFS_BIND_CODE(0x005d76c0, nfs::stl::PushBackInner_5d76c0);
NFS_DIAGNOSTIC_CODE(0x005d76c0, nfs::stl::PushBackInner_5d76c0);
NFS_BIND_CODE(0x00683610, nfs::stl::InsertReturning_683610);
NFS_DIAGNOSTIC_CODE(0x00683610, nfs::stl::InsertReturning_683610);
NFS_BIND_CODE(0x00683df0, nfs::stl::InsertOrdered_683df0);
NFS_DIAGNOSTIC_CODE(0x00683df0, nfs::stl::InsertOrdered_683df0);
NFS_BIND_CODE(0x006846a0, nfs::stl::MakeAndAppend_6846a0);
NFS_DIAGNOSTIC_CODE(0x006846a0, nfs::stl::MakeAndAppend_6846a0);
NFS_BIND_CODE(0x00712b70, nfs::stl::AppendUnique_712b70);
NFS_DIAGNOSTIC_CODE(0x00712b70, nfs::stl::AppendUnique_712b70);
NFS_BIND_CODE(0x005f50c0, nfs::stl::AppendRange_5f50c0);
NFS_DIAGNOSTIC_CODE(0x005f50c0, nfs::stl::AppendRange_5f50c0);
NFS_BIND_CODE(0x004399c0, nfs::stl::AppendFound_4399c0);
NFS_DIAGNOSTIC_CODE(0x004399c0, nfs::stl::AppendFound_4399c0);
