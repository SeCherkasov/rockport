#include "game/containers/linked_list.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/audio/banks/aems_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "core/original_data/shared/objects.h"


namespace nfs::containers {
void* NFS_THISCALL ClearPoolRing(void* self) {
    return static_cast<RingLinks*>(self)->ClearPooled();
}

struct NodeListEntries {
    static void* CreateTagged(const volatile NodeValueArguments& arguments) {
        return NodeList::CreateTaggedValueNodeArguments(arguments);
    }
    static void* Create(unsigned valueWords,
                        const volatile NodeValueArguments& arguments) {
        return NodeList::CreateWordNodeArguments(valueWords, arguments);
    }
};

__attribute__((naked)) RingValueNode* NFS_STDCALL NodeList::AllocateValueNodeFromCaller(
    RingLinks*, RingLinks*, const void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push $1; call %P0; "
                 "lea 8(%%esp),%%esp; ret $12"
                 :: "i"(&NodeListEntries::Create));
}
}  // namespace nfs::containers

namespace nfs::stl {
__attribute__((naked)) void* NFS_STDCALL NewTaggedValueNode(void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; "
                 "lea 4(%%esp),%%esp; ret $12"
                 :: "i"(&containers::NodeListEntries::CreateTagged));
}

// Preserve the original caller cells until after the allocation callback.
template <unsigned Words>
__attribute__((naked)) void* NFS_STDCALL NewValueNode(void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push $%c1; call %P0; "
                 "lea 8(%%esp),%%esp; ret $12"
                 :: "i"(&containers::NodeListEntries::Create), "i"(Words));
}

template <unsigned Words>
__attribute__((naked)) void* NFS_THISCALL NewListValueNode(
    void*, void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push $%c1; call %P0; "
                 "lea 8(%%esp),%%esp; ret $12"
                 :: "i"(&containers::NodeListEntries::Create), "i"(Words));
}

namespace {
using Links = containers::RingLinks;
using Head = containers::NodeList;
inline attrib::List* AsList(Head* self) { return reinterpret_cast<attrib::List*>(self); }
inline attrib::ListNode* AsNode(Links* node) { return reinterpret_cast<attrib::ListNode*>(node); }
inline Links* AsLinks(attrib::ListNode* node) { return reinterpret_cast<Links*>(node); }
}  // namespace

// Provider identities remain at namespace scope for existing registrations.
struct L_455520 {
    static Links* Buynode(Head* self, Links* next, Links* prev,
                          const void* value) {
        return AsLinks(::nfs::attrib::ListBuynode(
            AsList(self), AsNode(next), AsNode(prev),
            static_cast<void* const*>(value)));
    }
    static void Incsize(Head* self, unsigned count) {
        ::nfs::attrib::ListIncsize(AsList(self), count);
    }
};
// 0x00455550 / 0x004591B0
struct L_455550 {
    static Links* Buynode(Head* self, Links* next, Links* prev,
                          const void* value) {
        return AsLinks(::nfs::attrib::ListBuynode(
            AsList(self), AsNode(next), AsNode(prev),
            static_cast<void* const*>(value)));
    }
    static void Incsize(Head* self, unsigned count) {
        ::nfs::attrib::ListIncsize(AsList(self), count);
    }
};
// 0x00478EF0 / 0x00485A60
struct L_478ef0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0048C220 / 0x0048CC60
struct L_48c220 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x004C07C0 / 0x004CD140
struct L_4c07c0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x2u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x004C0840 / 0x004CD1E0
struct L_4c0840 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x004C6C60 / 0x004CD000
struct L_4c6c60 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x9u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x004C6CB0 / 0x004CD0A0
struct L_4c6cb0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(audio::PendingLoadNode::Create(
            reinterpret_cast<audio::PendingLoadNode*>(next),
            reinterpret_cast<audio::PendingLoadNode*>(prev),
            static_cast<const audio::AemsLoadRequest*>(value)));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x004EAF90 / 0x004F8F40
struct L_4eaf90 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x005D4800 / 0x005D62C0
struct L_5d4800 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateTaggedValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x005E6620 / 0x005EFF90
struct L_5e6620 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x005E69D0 / 0x005F0100
struct L_5e69d0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0060C960 / 0x00616A70
struct L_60c960 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0060CA40 / 0x00616D40
struct L_60ca40 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00635250 / 0x00645F10
struct L_635250 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x7u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};


// 0x00675670 / 0x006817D0
struct L_675670 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00675720 / 0x00681BD0
struct L_675720 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x3u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x006758B0 / 0x006820A0
struct L_6758b0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0xbu, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00675950 / 0x00682140
struct L_675950 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x006A62E0 / 0x006BA290
struct L_6a62e0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x006EFD10 / 0x006FA1A0
struct L_6efd10 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00705C80 / 0x0070F970
struct L_705c80 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x4u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00705CD0 / 0x0070FA10
struct L_705cd0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00705EF0 / 0x0070FB20
struct L_705ef0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return reinterpret_cast<Links*>(Head::CreateValueNode(next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00771900 / 0x0077E400
struct L_771900 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x2u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x00771940 / 0x0077E4A0
struct L_771940 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x10u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};

// 0x0041C340 / 0x00433DB0
struct L_41c340 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x1u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0041C370 / 0x00433EE0
struct L_41c370 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x1u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0041C3C0 / 0x00433F80
struct L_41c3c0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x1u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0041C450 / 0x00434100
struct L_41c450 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0xfu, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0041C490 / 0x004341A0
struct L_41c490 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x5u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0041C4E0 / 0x00434240
struct L_41c4e0 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x1u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};
// 0x0041C510 / 0x004342E0
struct L_41c510 {
    static Links* Buynode(Head*, Links* next, Links* prev,
                          const void* value) {
        return static_cast<Links*>(Head::CreateWordNode(0x1u, next, prev, value));
    }
    static void Incsize(Head* self, unsigned count) {
        self->AddSize(count);
    }
};

template <class T>
void NFS_THISCALL ListInsert(Head* self, Links* where, const void* value) {
    self->InsertBefore<T>(where, value);
}

template <class T>
void NFS_THISCALL ListPushBack(Head* self, const void* value) {
    self->PushBack<T>(value);
}

template <unsigned Size, bool Tagged>
void** NFS_THISCALL ListErase(void* self, void** result, void** node) {
    return static_cast<containers::NodeList*>(self)->Erase(
        result, reinterpret_cast<containers::RingLinks*>(node), Size, Tagged);
}

template <unsigned Size>
void* NewRingHead() { return containers::NodeList::CreateSentinel(Size); }

template <unsigned Size>
void* NFS_THISCALL InitializeRing(void* self) {
    return static_cast<containers::NodeList*>(self)->Initialize(Size);
}

template <unsigned Size>
void* NewRequiredRingHead() {
    return containers::NodeList::CreateRequiredSentinel(Size);
}

template <unsigned Size>
void* NewTaggedRingHead() {
    return containers::NodeList::CreateTaggedSentinel(
        Size, reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

template <unsigned Size>
void* NFS_THISCALL InitializeRequiredRing(void* self) {
    return static_cast<containers::NodeList*>(self)->InitializeRequired(Size);
}

template <unsigned Size>
void* NFS_THISCALL InitializeTaggedRing(void* self) {
    return static_cast<containers::NodeList*>(self)->InitializeTagged(
        Size, reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

void NFS_THISCALL Drain_41ae00(void* self) {
    static_cast<containers::NodeList*>(self)->DrainCaptured(0xcu);
}

void NFS_THISCALL ListIncsize(void* self, unsigned count) {
    static_cast<containers::NodeList*>(self)->AddSize(count);
}

template <unsigned Buynode>
void* NFS_THISCALL ListConstruct(void* self) {
    auto* const list = static_cast<containers::NodeList*>(self);
    if constexpr (Buynode == 0x0041b990u) {
        return list->Initialize(0x44u);
    } else if constexpr (Buynode == 0x0041b9e0u) {
        return list->Initialize(0x1cu);
    } else {
        static_assert(Buynode == 0x0041b720u || Buynode == 0x0041b840u ||
                      Buynode == 0x0041b8e0u || Buynode == 0x0041b930u ||
                      Buynode == 0x0041ba30u || Buynode == 0x0041ba80u ||
                      Buynode == 0x005e60d0u);
        return list->Initialize(0xcu);
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00459a60, nfs::stl::ListInsert<nfs::stl::L_455520>);
NFS_DIAGNOSTIC_CODE(0x00459a60, nfs::stl::ListInsert<nfs::stl::L_455520>);
NFS_BIND_CODE(0x00459aa0, nfs::stl::ListInsert<nfs::stl::L_455550>);
NFS_DIAGNOSTIC_CODE(0x00459aa0, nfs::stl::ListInsert<nfs::stl::L_455550>);
NFS_BIND_CODE(0x00485fc0, nfs::stl::ListInsert<nfs::stl::L_478ef0>);
NFS_DIAGNOSTIC_CODE(0x00485fc0, nfs::stl::ListInsert<nfs::stl::L_478ef0>);
NFS_BIND_CODE(0x0048cd90, nfs::stl::ListInsert<nfs::stl::L_48c220>);
NFS_DIAGNOSTIC_CODE(0x0048cd90, nfs::stl::ListInsert<nfs::stl::L_48c220>);
NFS_BIND_CODE(0x004cd820, nfs::stl::ListInsert<nfs::stl::L_4c6c60>);
NFS_DIAGNOSTIC_CODE(0x004cd820, nfs::stl::ListInsert<nfs::stl::L_4c6c60>);
NFS_BIND_CODE(0x004cd860, nfs::stl::ListInsert<nfs::stl::L_4c6cb0>);
NFS_DIAGNOSTIC_CODE(0x004cd860, nfs::stl::ListInsert<nfs::stl::L_4c6cb0>);
NFS_BIND_CODE(0x004cd8a0, nfs::stl::ListInsert<nfs::stl::L_4c07c0>);
NFS_DIAGNOSTIC_CODE(0x004cd8a0, nfs::stl::ListInsert<nfs::stl::L_4c07c0>);
NFS_BIND_CODE(0x004cd8e0, nfs::stl::ListInsert<nfs::stl::L_4c0840>);
NFS_DIAGNOSTIC_CODE(0x004cd8e0, nfs::stl::ListInsert<nfs::stl::L_4c0840>);
NFS_BIND_CODE(0x004f9d50, nfs::stl::ListInsert<nfs::stl::L_4eaf90>);
NFS_DIAGNOSTIC_CODE(0x004f9d50, nfs::stl::ListInsert<nfs::stl::L_4eaf90>);
NFS_BIND_CODE(0x005d6560, nfs::stl::ListInsert<nfs::stl::L_5d4800>);
NFS_DIAGNOSTIC_CODE(0x005d6560, nfs::stl::ListInsert<nfs::stl::L_5d4800>);
NFS_BIND_CODE(0x005f24a0, nfs::stl::ListInsert<nfs::stl::L_5e6620>);
NFS_DIAGNOSTIC_CODE(0x005f24a0, nfs::stl::ListInsert<nfs::stl::L_5e6620>);
NFS_BIND_CODE(0x005f25e0, nfs::stl::ListInsert<nfs::stl::L_5e69d0>);
NFS_DIAGNOSTIC_CODE(0x005f25e0, nfs::stl::ListInsert<nfs::stl::L_5e69d0>);
NFS_BIND_CODE(0x00619c70, nfs::stl::ListInsert<nfs::stl::L_60c960>);
NFS_DIAGNOSTIC_CODE(0x00619c70, nfs::stl::ListInsert<nfs::stl::L_60c960>);
NFS_BIND_CODE(0x00619da0, nfs::stl::ListInsert<nfs::stl::L_60ca40>);
NFS_DIAGNOSTIC_CODE(0x00619da0, nfs::stl::ListInsert<nfs::stl::L_60ca40>);
NFS_BIND_CODE(0x00646ae0, nfs::stl::ListInsert<nfs::stl::L_635250>);
NFS_DIAGNOSTIC_CODE(0x00646ae0, nfs::stl::ListInsert<nfs::stl::L_635250>);
NFS_BIND_CODE(0x00682eb0, nfs::stl::ListInsert<nfs::stl::L_675670>);
NFS_DIAGNOSTIC_CODE(0x00682eb0, nfs::stl::ListInsert<nfs::stl::L_675670>);
NFS_BIND_CODE(0x00682ef0, nfs::stl::ListInsert<nfs::stl::L_675720>);
NFS_DIAGNOSTIC_CODE(0x00682ef0, nfs::stl::ListInsert<nfs::stl::L_675720>);
NFS_BIND_CODE(0x00682fd0, nfs::stl::ListInsert<nfs::stl::L_6758b0>);
NFS_DIAGNOSTIC_CODE(0x00682fd0, nfs::stl::ListInsert<nfs::stl::L_6758b0>);
NFS_BIND_CODE(0x00683010, nfs::stl::ListInsert<nfs::stl::L_675950>);
NFS_DIAGNOSTIC_CODE(0x00683010, nfs::stl::ListInsert<nfs::stl::L_675950>);
NFS_BIND_CODE(0x006bb310, nfs::stl::ListInsert<nfs::stl::L_6a62e0>);
NFS_DIAGNOSTIC_CODE(0x006bb310, nfs::stl::ListInsert<nfs::stl::L_6a62e0>);
NFS_BIND_CODE(0x006fb510, nfs::stl::ListInsert<nfs::stl::L_6efd10>);
NFS_DIAGNOSTIC_CODE(0x006fb510, nfs::stl::ListInsert<nfs::stl::L_6efd10>);
NFS_BIND_CODE(0x007102f0, nfs::stl::ListInsert<nfs::stl::L_705c80>);
NFS_DIAGNOSTIC_CODE(0x007102f0, nfs::stl::ListInsert<nfs::stl::L_705c80>);
NFS_BIND_CODE(0x00710330, nfs::stl::ListInsert<nfs::stl::L_705cd0>);
NFS_DIAGNOSTIC_CODE(0x00710330, nfs::stl::ListInsert<nfs::stl::L_705cd0>);
NFS_BIND_CODE(0x00710550, nfs::stl::ListInsert<nfs::stl::L_705ef0>);
NFS_DIAGNOSTIC_CODE(0x00710550, nfs::stl::ListInsert<nfs::stl::L_705ef0>);
NFS_BIND_CODE(0x00780c80, nfs::stl::ListInsert<nfs::stl::L_771900>);
NFS_DIAGNOSTIC_CODE(0x00780c80, nfs::stl::ListInsert<nfs::stl::L_771900>);
NFS_BIND_CODE(0x00780cc0, nfs::stl::ListInsert<nfs::stl::L_771940>);
NFS_DIAGNOSTIC_CODE(0x00780cc0, nfs::stl::ListInsert<nfs::stl::L_771940>);
NFS_BIND_CODE(0x00459e80, nfs::stl::ListPushBack<nfs::stl::L_455520>);
NFS_DIAGNOSTIC_CODE(0x00459e80, nfs::stl::ListPushBack<nfs::stl::L_455520>);
NFS_BIND_CODE(0x00459ec0, nfs::stl::ListPushBack<nfs::stl::L_455550>);
NFS_DIAGNOSTIC_CODE(0x00459ec0, nfs::stl::ListPushBack<nfs::stl::L_455550>);
NFS_BIND_CODE(0x00486020, nfs::stl::ListPushBack<nfs::stl::L_478ef0>);
NFS_DIAGNOSTIC_CODE(0x00486020, nfs::stl::ListPushBack<nfs::stl::L_478ef0>);
NFS_BIND_CODE(0x0048d010, nfs::stl::ListPushBack<nfs::stl::L_48c220>);
NFS_DIAGNOSTIC_CODE(0x0048d010, nfs::stl::ListPushBack<nfs::stl::L_48c220>);
NFS_BIND_CODE(0x004ce630, nfs::stl::ListPushBack<nfs::stl::L_4c6c60>);
NFS_DIAGNOSTIC_CODE(0x004ce630, nfs::stl::ListPushBack<nfs::stl::L_4c6c60>);
NFS_BIND_CODE(0x004ce670, nfs::stl::ListPushBack<nfs::stl::L_4c6cb0>);
NFS_DIAGNOSTIC_CODE(0x004ce670, nfs::stl::ListPushBack<nfs::stl::L_4c6cb0>);
NFS_BIND_CODE(0x004ce6b0, nfs::stl::ListPushBack<nfs::stl::L_4c07c0>);
NFS_DIAGNOSTIC_CODE(0x004ce6b0, nfs::stl::ListPushBack<nfs::stl::L_4c07c0>);
NFS_BIND_CODE(0x004ce6f0, nfs::stl::ListPushBack<nfs::stl::L_4c0840>);
NFS_DIAGNOSTIC_CODE(0x004ce6f0, nfs::stl::ListPushBack<nfs::stl::L_4c0840>);
NFS_BIND_CODE(0x004f9e00, nfs::stl::ListPushBack<nfs::stl::L_4eaf90>);
NFS_DIAGNOSTIC_CODE(0x004f9e00, nfs::stl::ListPushBack<nfs::stl::L_4eaf90>);
NFS_BIND_CODE(0x005d7220, nfs::stl::ListPushBack<nfs::stl::L_5d4800>);
NFS_DIAGNOSTIC_CODE(0x005d7220, nfs::stl::ListPushBack<nfs::stl::L_5d4800>);
NFS_BIND_CODE(0x005f3390, nfs::stl::ListPushBack<nfs::stl::L_5e6620>);
NFS_DIAGNOSTIC_CODE(0x005f3390, nfs::stl::ListPushBack<nfs::stl::L_5e6620>);
NFS_BIND_CODE(0x005f3420, nfs::stl::ListPushBack<nfs::stl::L_5e69d0>);
NFS_DIAGNOSTIC_CODE(0x005f3420, nfs::stl::ListPushBack<nfs::stl::L_5e69d0>);
NFS_BIND_CODE(0x0061c730, nfs::stl::ListPushBack<nfs::stl::L_60c960>);
NFS_DIAGNOSTIC_CODE(0x0061c730, nfs::stl::ListPushBack<nfs::stl::L_60c960>);
NFS_BIND_CODE(0x0061c7c0, nfs::stl::ListPushBack<nfs::stl::L_60ca40>);
NFS_DIAGNOSTIC_CODE(0x0061c7c0, nfs::stl::ListPushBack<nfs::stl::L_60ca40>);
NFS_BIND_CODE(0x00647480, nfs::stl::ListPushBack<nfs::stl::L_635250>);
NFS_DIAGNOSTIC_CODE(0x00647480, nfs::stl::ListPushBack<nfs::stl::L_635250>);
NFS_BIND_CODE(0x006835d0, nfs::stl::ListPushBack<nfs::stl::L_675670>);
NFS_DIAGNOSTIC_CODE(0x006835d0, nfs::stl::ListPushBack<nfs::stl::L_675670>);
NFS_BIND_CODE(0x00683650, nfs::stl::ListPushBack<nfs::stl::L_675720>);
NFS_DIAGNOSTIC_CODE(0x00683650, nfs::stl::ListPushBack<nfs::stl::L_675720>);
NFS_BIND_CODE(0x006836f0, nfs::stl::ListPushBack<nfs::stl::L_6758b0>);
NFS_DIAGNOSTIC_CODE(0x006836f0, nfs::stl::ListPushBack<nfs::stl::L_6758b0>);
NFS_BIND_CODE(0x00683730, nfs::stl::ListPushBack<nfs::stl::L_675950>);
NFS_DIAGNOSTIC_CODE(0x00683730, nfs::stl::ListPushBack<nfs::stl::L_675950>);
NFS_BIND_CODE(0x006bb580, nfs::stl::ListPushBack<nfs::stl::L_6a62e0>);
NFS_DIAGNOSTIC_CODE(0x006bb580, nfs::stl::ListPushBack<nfs::stl::L_6a62e0>);
NFS_BIND_CODE(0x006fb9d0, nfs::stl::ListPushBack<nfs::stl::L_6efd10>);
NFS_DIAGNOSTIC_CODE(0x006fb9d0, nfs::stl::ListPushBack<nfs::stl::L_6efd10>);
NFS_BIND_CODE(0x00712280, nfs::stl::ListPushBack<nfs::stl::L_705c80>);
NFS_DIAGNOSTIC_CODE(0x00712280, nfs::stl::ListPushBack<nfs::stl::L_705c80>);
NFS_BIND_CODE(0x007124b0, nfs::stl::ListPushBack<nfs::stl::L_705ef0>);
NFS_DIAGNOSTIC_CODE(0x007124b0, nfs::stl::ListPushBack<nfs::stl::L_705ef0>);
NFS_BIND_CODE(0x00782040, nfs::stl::ListPushBack<nfs::stl::L_771900>);
NFS_DIAGNOSTIC_CODE(0x00782040, nfs::stl::ListPushBack<nfs::stl::L_771900>);
NFS_BIND_CODE(0x00782080, nfs::stl::ListPushBack<nfs::stl::L_771940>);
NFS_DIAGNOSTIC_CODE(0x00782080, nfs::stl::ListPushBack<nfs::stl::L_771940>);
NFS_BIND_CODE(0x00435500, nfs::stl::ListInsert<nfs::stl::L_41c340>);
NFS_DIAGNOSTIC_CODE(0x00435500, nfs::stl::ListInsert<nfs::stl::L_41c340>);
NFS_BIND_CODE(0x00435540, nfs::stl::ListInsert<nfs::stl::L_41c370>);
NFS_DIAGNOSTIC_CODE(0x00435540, nfs::stl::ListInsert<nfs::stl::L_41c370>);
NFS_BIND_CODE(0x004355f0, nfs::stl::ListInsert<nfs::stl::L_41c3c0>);
NFS_DIAGNOSTIC_CODE(0x004355f0, nfs::stl::ListInsert<nfs::stl::L_41c3c0>);
NFS_BIND_CODE(0x00435740, nfs::stl::ListInsert<nfs::stl::L_41c450>);
NFS_DIAGNOSTIC_CODE(0x00435740, nfs::stl::ListInsert<nfs::stl::L_41c450>);
NFS_BIND_CODE(0x00435780, nfs::stl::ListInsert<nfs::stl::L_41c490>);
NFS_DIAGNOSTIC_CODE(0x00435780, nfs::stl::ListInsert<nfs::stl::L_41c490>);
NFS_BIND_CODE(0x004357c0, nfs::stl::ListInsert<nfs::stl::L_41c4e0>);
NFS_DIAGNOSTIC_CODE(0x004357c0, nfs::stl::ListInsert<nfs::stl::L_41c4e0>);
NFS_BIND_CODE(0x00435800, nfs::stl::ListInsert<nfs::stl::L_41c510>);
NFS_DIAGNOSTIC_CODE(0x00435800, nfs::stl::ListInsert<nfs::stl::L_41c510>);
NFS_BIND_CODE(0x00438270, nfs::stl::ListPushBack<nfs::stl::L_41c340>);
NFS_DIAGNOSTIC_CODE(0x00438270, nfs::stl::ListPushBack<nfs::stl::L_41c340>);
NFS_BIND_CODE(0x004382b0, nfs::stl::ListPushBack<nfs::stl::L_41c370>);
NFS_DIAGNOSTIC_CODE(0x004382b0, nfs::stl::ListPushBack<nfs::stl::L_41c370>);
NFS_BIND_CODE(0x004383f0, nfs::stl::ListPushBack<nfs::stl::L_41c3c0>);
NFS_DIAGNOSTIC_CODE(0x004383f0, nfs::stl::ListPushBack<nfs::stl::L_41c3c0>);
NFS_BIND_CODE(0x00438550, nfs::stl::ListPushBack<nfs::stl::L_41c450>);
NFS_DIAGNOSTIC_CODE(0x00438550, nfs::stl::ListPushBack<nfs::stl::L_41c450>);
NFS_BIND_CODE(0x00438590, nfs::stl::ListPushBack<nfs::stl::L_41c490>);
NFS_DIAGNOSTIC_CODE(0x00438590, nfs::stl::ListPushBack<nfs::stl::L_41c490>);
NFS_BIND_CODE(0x004385d0, nfs::stl::ListPushBack<nfs::stl::L_41c4e0>);
NFS_DIAGNOSTIC_CODE(0x004385d0, nfs::stl::ListPushBack<nfs::stl::L_41c4e0>);
NFS_BIND_CODE(0x00438610, nfs::stl::ListPushBack<nfs::stl::L_41c510>);
NFS_DIAGNOSTIC_CODE(0x00438610, nfs::stl::ListPushBack<nfs::stl::L_41c510>);
NFS_BIND_CODE(0x00424700, nfs::stl::ListErase<0x44, false>);
NFS_DIAGNOSTIC_CODE(0x00424700, nfs::stl::ListErase<0x44, false>);
NFS_BIND_CODE(0x0042c950, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x0042c950, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x0042ca00, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x0042ca00, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x0042cae0, nfs::stl::ListErase<0x1c, false>);
NFS_DIAGNOSTIC_CODE(0x0042cae0, nfs::stl::ListErase<0x1c, false>);
NFS_BIND_CODE(0x0042cb20, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x0042cb20, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x0042cb60, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x0042cb60, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x00457010, nfs::stl::ListErase<0xc, true>);
NFS_DIAGNOSTIC_CODE(0x00457010, nfs::stl::ListErase<0xc, true>);
NFS_BIND_CODE(0x00457050, nfs::stl::ListErase<0xc, true>);
NFS_DIAGNOSTIC_CODE(0x00457050, nfs::stl::ListErase<0xc, true>);
NFS_BIND_CODE(0x00480900, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x00480900, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x004c6960, nfs::stl::ListErase<0x30, false>);
NFS_DIAGNOSTIC_CODE(0x004c6960, nfs::stl::ListErase<0x30, false>);
NFS_BIND_CODE(0x0060fd50, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x0060fd50, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x0063fad0, nfs::stl::ListErase<0x1c, false>);
NFS_DIAGNOSTIC_CODE(0x0063fad0, nfs::stl::ListErase<0x1c, false>);
NFS_BIND_CODE(0x0067adc0, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x0067adc0, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x0067d1c0, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x0067d1c0, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x006b4db0, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x006b4db0, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x006f3630, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x006f3630, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x00708a00, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x00708a00, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x00708c60, nfs::stl::ListErase<0xc, false>);
NFS_DIAGNOSTIC_CODE(0x00708c60, nfs::stl::ListErase<0xc, false>);
NFS_BIND_CODE(0x0070b120, nfs::stl::ListErase<0x18, false>);
NFS_DIAGNOSTIC_CODE(0x0070b120, nfs::stl::ListErase<0x18, false>);
NFS_BIND_CODE(0x00779ab0, nfs::stl::ListErase<0x10, false>);
NFS_DIAGNOSTIC_CODE(0x00779ab0, nfs::stl::ListErase<0x10, false>);
NFS_BIND_CODE(0x0042fbd0, nfs::stl::ListConstruct<0x0041b720>);
NFS_DIAGNOSTIC_CODE(0x0042fbd0, nfs::stl::ListConstruct<0x0041b720>);
NFS_BIND_CODE(0x0042fc20, nfs::stl::ListConstruct<0x0041b840>);
NFS_DIAGNOSTIC_CODE(0x0042fc20, nfs::stl::ListConstruct<0x0041b840>);
NFS_BIND_CODE(0x0042fcf0, nfs::stl::ListConstruct<0x0041b8e0>);
NFS_DIAGNOSTIC_CODE(0x0042fcf0, nfs::stl::ListConstruct<0x0041b8e0>);
NFS_BIND_CODE(0x0042fd40, nfs::stl::ListConstruct<0x0041b930>);
NFS_DIAGNOSTIC_CODE(0x0042fd40, nfs::stl::ListConstruct<0x0041b930>);
NFS_BIND_CODE(0x0042fe50, nfs::stl::ListConstruct<0x0041b990>);
NFS_DIAGNOSTIC_CODE(0x0042fe50, nfs::stl::ListConstruct<0x0041b990>);
NFS_BIND_CODE(0x0042fea0, nfs::stl::ListConstruct<0x0041b9e0>);
NFS_DIAGNOSTIC_CODE(0x0042fea0, nfs::stl::ListConstruct<0x0041b9e0>);
NFS_BIND_CODE(0x0042fef0, nfs::stl::ListConstruct<0x0041ba30>);
NFS_DIAGNOSTIC_CODE(0x0042fef0, nfs::stl::ListConstruct<0x0041ba30>);
NFS_BIND_CODE(0x0042ff40, nfs::stl::ListConstruct<0x0041ba80>);
NFS_DIAGNOSTIC_CODE(0x0042ff40, nfs::stl::ListConstruct<0x0041ba80>);
NFS_BIND_CODE(0x00430730, nfs::stl::ListConstruct<0x0041b840>);
NFS_DIAGNOSTIC_CODE(0x00430730, nfs::stl::ListConstruct<0x0041b840>);
NFS_BIND_CODE(0x00430940, nfs::stl::ListConstruct<0x0041b930>);
NFS_DIAGNOSTIC_CODE(0x00430940, nfs::stl::ListConstruct<0x0041b930>);
NFS_BIND_CODE(0x004309b0, nfs::stl::ListConstruct<0x0041b990>);
NFS_DIAGNOSTIC_CODE(0x004309b0, nfs::stl::ListConstruct<0x0041b990>);
NFS_BIND_CODE(0x00430a00, nfs::stl::ListConstruct<0x0041b9e0>);
NFS_DIAGNOSTIC_CODE(0x00430a00, nfs::stl::ListConstruct<0x0041b9e0>);
NFS_BIND_CODE(0x00430a50, nfs::stl::ListConstruct<0x0041ba30>);
NFS_DIAGNOSTIC_CODE(0x00430a50, nfs::stl::ListConstruct<0x0041ba30>);
NFS_BIND_CODE(0x00430aa0, nfs::stl::ListConstruct<0x0041ba80>);
NFS_DIAGNOSTIC_CODE(0x00430aa0, nfs::stl::ListConstruct<0x0041ba80>);
NFS_BIND_CODE(0x00432690, nfs::stl::ListConstruct<0x0041b8e0>);
NFS_DIAGNOSTIC_CODE(0x00432690, nfs::stl::ListConstruct<0x0041b8e0>);
NFS_BIND_CODE(0x00433740, nfs::stl::ListConstruct<0x0041b8e0>);
NFS_DIAGNOSTIC_CODE(0x00433740, nfs::stl::ListConstruct<0x0041b8e0>);
NFS_BIND_CODE(0x005eec50, nfs::stl::ListConstruct<0x005e60d0>);
NFS_DIAGNOSTIC_CODE(0x005eec50, nfs::stl::ListConstruct<0x005e60d0>);
NFS_BIND_CODE(0x0041ae00, nfs::stl::Drain_41ae00);
NFS_DIAGNOSTIC_CODE(0x0041ae00, nfs::stl::Drain_41ae00);
NFS_BIND_CODE(0x0041af70, nfs::stl::Drain_41ae00);
NFS_DIAGNOSTIC_CODE(0x0041af70, nfs::stl::Drain_41ae00);     // byte-for-byte twin
NFS_BIND_CODE(0x00635060, nfs::stl::NewRingHead<0x24u>);
NFS_DIAGNOSTIC_CODE(0x00635060, nfs::stl::NewRingHead<0x24u>);
NFS_BIND_CODE(0x00675650, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00675650, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x00705820, nfs::stl::NewRingHead<0x18u>);
NFS_DIAGNOSTIC_CODE(0x00705820, nfs::stl::NewRingHead<0x18u>);
NFS_BIND_CODE(0x00705870, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00705870, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x00771580, nfs::stl::NewRingHead<0x10u>);
NFS_DIAGNOSTIC_CODE(0x00771580, nfs::stl::NewRingHead<0x10u>);
NFS_BIND_CODE(0x00771600, nfs::stl::NewRingHead<0x48u>);
NFS_DIAGNOSTIC_CODE(0x00771600, nfs::stl::NewRingHead<0x48u>);
NFS_BIND_CODE(0x00478d40, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00478d40, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0048c190, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0048c190, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x004c03c0, nfs::stl::NewRingHead<0x10u>);
NFS_DIAGNOSTIC_CODE(0x004c03c0, nfs::stl::NewRingHead<0x10u>);
NFS_BIND_CODE(0x004c03f0, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x004c03f0, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x004eaa90, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x004eaa90, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x005e60d0, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x005e60d0, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x005e6490, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x005e6490, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0060c6e0, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0060c6e0, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0060c820, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0060c820, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x00674a50, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00674a50, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x00674bd0, nfs::stl::NewRingHead<0x14u>);
NFS_DIAGNOSTIC_CODE(0x00674bd0, nfs::stl::NewRingHead<0x14u>);
NFS_BIND_CODE(0x00674e30, nfs::stl::NewRingHead<0x34u>);
NFS_DIAGNOSTIC_CODE(0x00674e30, nfs::stl::NewRingHead<0x34u>);
NFS_BIND_CODE(0x006a57e0, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006a57e0, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x006a5fe0, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006a5fe0, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x00705a20, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00705a20, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x00478ec0, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00478ec0, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0041b720, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041b720, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0041b840, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041b840, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0041b8e0, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041b8e0, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0041b930, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041b930, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0041b990, nfs::stl::NewRingHead<0x44u>);
NFS_DIAGNOSTIC_CODE(0x0041b990, nfs::stl::NewRingHead<0x44u>);
NFS_BIND_CODE(0x0041b9e0, nfs::stl::NewRingHead<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x0041b9e0, nfs::stl::NewRingHead<0x1cu>);
NFS_BIND_CODE(0x0041ba30, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041ba30, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x0041ba80, nfs::stl::NewRingHead<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041ba80, nfs::stl::NewRingHead<0xcu>);
NFS_BIND_CODE(0x00433db0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00433db0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00433ee0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00433ee0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00433f80, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00433f80, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00434100, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00434100, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x004341a0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x004341a0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00434240, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00434240, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x004342e0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x004342e0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x0048cc60, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x0048cc60, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x004cd000, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x004cd000, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x004cd140, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x004cd140, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x004cd1e0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x004cd1e0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x004f8f40, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x004f8f40, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x005d62c0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x005d62c0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x005eff90, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x005eff90, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x005f0100, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x005f0100, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00616a70, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00616a70, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00616d40, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00616d40, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00645f10, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00645f10, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x006817d0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x006817d0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x00681bd0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00681bd0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x006820a0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x006820a0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x006ba290, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x006ba290, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x006fa1a0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x006fa1a0, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x0070f970, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x0070f970, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x0070fa10, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x0070fa10, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x0070fb20, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x0070fb20, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x0077e400, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x0077e400, nfs::stl::ListIncsize);
NFS_BIND_CODE(0x0077e4a0, nfs::stl::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x0077e4a0, nfs::stl::ListIncsize);

NFS_BIND_CODE(0x00483e90, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00483e90, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00483f80, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00483f80, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00484010, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00484010, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00484090, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00484090, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00484bd0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00484bd0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0048c950, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0048c950, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0048c9a0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0048c9a0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0048c9f0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0048c9f0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x004cb860, nfs::stl::InitializeRing<0x10u>);
NFS_DIAGNOSTIC_CODE(0x004cb860, nfs::stl::InitializeRing<0x10u>);
NFS_BIND_CODE(0x004cb8b0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x004cb8b0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x004cc650, nfs::stl::InitializeRing<0x10u>);
NFS_DIAGNOSTIC_CODE(0x004cc650, nfs::stl::InitializeRing<0x10u>);
NFS_BIND_CODE(0x004cc710, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x004cc710, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x004f5070, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x004f5070, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x004f5270, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x004f5270, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x005ee360, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x005ee360, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x005ee430, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x005ee430, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x005eeeb0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x005eeeb0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00613410, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00613410, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006134e0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006134e0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006136c0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006136c0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00613770, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00613770, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00644590, nfs::stl::InitializeRing<0x24u>);
NFS_DIAGNOSTIC_CODE(0x00644590, nfs::stl::InitializeRing<0x24u>);
NFS_BIND_CODE(0x00644a90, nfs::stl::InitializeRing<0x24u>);
NFS_DIAGNOSTIC_CODE(0x00644a90, nfs::stl::InitializeRing<0x24u>);
NFS_BIND_CODE(0x00680000, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00680000, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00680050, nfs::stl::InitializeRing<0x14u>);
NFS_DIAGNOSTIC_CODE(0x00680050, nfs::stl::InitializeRing<0x14u>);
NFS_BIND_CODE(0x00680150, nfs::stl::InitializeRing<0x34u>);
NFS_DIAGNOSTIC_CODE(0x00680150, nfs::stl::InitializeRing<0x34u>);
NFS_BIND_CODE(0x00680480, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00680480, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006807f0, nfs::stl::InitializeRing<0x14u>);
NFS_DIAGNOSTIC_CODE(0x006807f0, nfs::stl::InitializeRing<0x14u>);
NFS_BIND_CODE(0x006809a0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006809a0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00680b90, nfs::stl::InitializeRing<0x34u>);
NFS_DIAGNOSTIC_CODE(0x00680b90, nfs::stl::InitializeRing<0x34u>);
NFS_BIND_CODE(0x00680fd0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00680fd0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00681290, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00681290, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006816c0, nfs::stl::InitializeRing<0x34u>);
NFS_DIAGNOSTIC_CODE(0x006816c0, nfs::stl::InitializeRing<0x34u>);
NFS_BIND_CODE(0x00681710, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00681710, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x00682a90, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00682a90, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006b74a0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006b74a0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006b74f0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006b74f0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006b8780, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006b8780, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x006b8d90, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x006b8d90, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0070dd00, nfs::stl::InitializeRing<0x18u>);
NFS_DIAGNOSTIC_CODE(0x0070dd00, nfs::stl::InitializeRing<0x18u>);
NFS_BIND_CODE(0x0070dd50, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0070dd50, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0070de40, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0070de40, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0070e4d0, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0070e4d0, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0070e830, nfs::stl::InitializeRing<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0070e830, nfs::stl::InitializeRing<0xcu>);
NFS_BIND_CODE(0x0070e9e0, nfs::stl::InitializeRing<0x18u>);
NFS_DIAGNOSTIC_CODE(0x0070e9e0, nfs::stl::InitializeRing<0x18u>);
NFS_BIND_CODE(0x0077cf00, nfs::stl::InitializeRing<0x10u>);
NFS_DIAGNOSTIC_CODE(0x0077cf00, nfs::stl::InitializeRing<0x10u>);
NFS_BIND_CODE(0x0077cf50, nfs::stl::InitializeRing<0x48u>);
NFS_DIAGNOSTIC_CODE(0x0077cf50, nfs::stl::InitializeRing<0x48u>);
NFS_BIND_CODE(0x0077d2e0, nfs::stl::InitializeRing<0x10u>);
NFS_DIAGNOSTIC_CODE(0x0077d2e0, nfs::stl::InitializeRing<0x10u>);
NFS_BIND_CODE(0x0077d330, nfs::stl::InitializeRing<0x48u>);
NFS_DIAGNOSTIC_CODE(0x0077d330, nfs::stl::InitializeRing<0x48u>);
NFS_BIND_CODE(0x0077d450, nfs::stl::InitializeRing<0x10u>);
NFS_DIAGNOSTIC_CODE(0x0077d450, nfs::stl::InitializeRing<0x10u>);

NFS_BIND_CODE(0x004c00a0, nfs::stl::NewRequiredRingHead<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x004c00a0, nfs::stl::NewRequiredRingHead<0x2cu>);
NFS_BIND_CODE(0x004c00c0, nfs::stl::NewRequiredRingHead<0x30u>);
NFS_DIAGNOSTIC_CODE(0x004c00c0, nfs::stl::NewRequiredRingHead<0x30u>);
NFS_BIND_CODE(0x005d47c0, nfs::stl::NewTaggedRingHead<0x18u>);
NFS_DIAGNOSTIC_CODE(0x005d47c0, nfs::stl::NewTaggedRingHead<0x18u>);
NFS_BIND_CODE(0x004cb7c0, nfs::stl::InitializeRequiredRing<0x30u>);
NFS_DIAGNOSTIC_CODE(0x004cb7c0, nfs::stl::InitializeRequiredRing<0x30u>);
NFS_BIND_CODE(0x004cc530, nfs::stl::InitializeRequiredRing<0x30u>);
NFS_DIAGNOSTIC_CODE(0x004cc530, nfs::stl::InitializeRequiredRing<0x30u>);
NFS_BIND_CODE(0x004ccd40, nfs::stl::InitializeRequiredRing<0x30u>);
NFS_DIAGNOSTIC_CODE(0x004ccd40, nfs::stl::InitializeRequiredRing<0x30u>);
NFS_BIND_CODE(0x005d5280, nfs::stl::InitializeTaggedRing<0x18u>);
NFS_DIAGNOSTIC_CODE(0x005d5280, nfs::stl::InitializeTaggedRing<0x18u>);
NFS_BIND_CODE(0x005d59b0, nfs::stl::InitializeTaggedRing<0x18u>);
NFS_DIAGNOSTIC_CODE(0x005d59b0, nfs::stl::InitializeTaggedRing<0x18u>);

NFS_BIND_CODE(0x00478ef0, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x00478ef0, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x0048c220, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x0048c220, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x004c0840, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x004c0840, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x004eaf90, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x004eaf90, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x005e6620, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x005e6620, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x005e69d0, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x005e69d0, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x0060c960, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x0060c960, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x0060ca40, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x0060ca40, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x00675670, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x00675670, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x00675950, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x00675950, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x006a62e0, nfs::stl::NewListValueNode<1u>);
NFS_DIAGNOSTIC_CODE(0x006a62e0, nfs::stl::NewListValueNode<1u>);
NFS_BIND_CODE(0x006efd10, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x006efd10, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x00705cd0, nfs::stl::NewListValueNode<1u>);
NFS_DIAGNOSTIC_CODE(0x00705cd0, nfs::stl::NewListValueNode<1u>);
NFS_BIND_CODE(0x00705ef0, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_DIAGNOSTIC_CODE(0x00705ef0, nfs::containers::NodeList::AllocateValueNodeFromCaller);
NFS_BIND_CODE(0x0041c450, nfs::stl::NewValueNode<15u>);
NFS_DIAGNOSTIC_CODE(0x0041c450, nfs::stl::NewValueNode<15u>);
NFS_BIND_CODE(0x0041c490, nfs::stl::NewValueNode<5u>);
NFS_DIAGNOSTIC_CODE(0x0041c490, nfs::stl::NewValueNode<5u>);
NFS_BIND_CODE(0x004c07c0, nfs::stl::NewValueNode<2u>);
NFS_DIAGNOSTIC_CODE(0x004c07c0, nfs::stl::NewValueNode<2u>);
NFS_BIND_CODE(0x004c6c60, nfs::stl::NewValueNode<9u>);
NFS_DIAGNOSTIC_CODE(0x004c6c60, nfs::stl::NewValueNode<9u>);
NFS_BIND_CODE(0x00635250, nfs::stl::NewValueNode<7u>);
NFS_DIAGNOSTIC_CODE(0x00635250, nfs::stl::NewValueNode<7u>);
NFS_BIND_CODE(0x00675720, nfs::stl::NewValueNode<3u>);
NFS_DIAGNOSTIC_CODE(0x00675720, nfs::stl::NewValueNode<3u>);
NFS_BIND_CODE(0x006758b0, nfs::stl::NewValueNode<11u>);
NFS_DIAGNOSTIC_CODE(0x006758b0, nfs::stl::NewValueNode<11u>);
NFS_BIND_CODE(0x00705c80, nfs::stl::NewValueNode<4u>);
NFS_DIAGNOSTIC_CODE(0x00705c80, nfs::stl::NewValueNode<4u>);
NFS_BIND_CODE(0x00771900, nfs::stl::NewValueNode<2u>);
NFS_DIAGNOSTIC_CODE(0x00771900, nfs::stl::NewValueNode<2u>);
NFS_BIND_CODE(0x00771940, nfs::stl::NewValueNode<16u>);
NFS_DIAGNOSTIC_CODE(0x00771940, nfs::stl::NewValueNode<16u>);

NFS_BIND_CODE(0x005d4800, nfs::stl::NewTaggedValueNode);
NFS_DIAGNOSTIC_CODE(0x005d4800, nfs::stl::NewTaggedValueNode);

NFS_BIND_CODE(0x004c78d0, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x004c78d0, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x00506630, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x00506630, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x00506660, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x00506660, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x00507e60, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x00507e60, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x00594a20, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x00594a20, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x00594c70, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x00594c70, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x005999c0, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x005999c0, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x005d8ef0, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x005d8ef0, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x0072d570, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x0072d570, nfs::containers::ClearPoolRing);
NFS_BIND_CODE(0x007be920, nfs::containers::ClearPoolRing);
NFS_DIAGNOSTIC_CODE(0x007be920, nfs::containers::ClearPoolRing);
