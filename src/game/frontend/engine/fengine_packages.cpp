#include "game/memory/runtime_memory.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_reader.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include <bit>

namespace nfs::stl {
void NFS_THISCALL UnlinkAndPoison(void* list, unsigned* node);
}
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}

namespace nfs::frontend {
namespace {

template <class Node, class List>
Node* AppendPackage(volatile List& list, Node* node,
                    Node* volatile& tail, volatile unsigned& count) {
    Node* const cursor = tail;
    if (node != nullptr) {
        auto* const fields = static_cast<volatile Node*>(node);
        if (cursor != nullptr) {
            auto* const cursorFields = static_cast<volatile Node*>(cursor);
            Node* const after = cursorFields->next;
            fields->next = after;
            if (after != nullptr) {
                static_cast<volatile Node*>(after)->previous = node;
            }
            fields->previous = cursor;
            cursorFields->next = node;
        } else {
            Node* const head = list.head;
            fields->next = head;
            if (head != nullptr) {
                static_cast<volatile Node*>(head)->previous = node;
            }
            fields->previous = nullptr;
            list.head = node;
        }
        if (tail == cursor) {
            tail = node;
        }
        count = count + 1u;
    }
    return node;
}

template <class Node, class List>
Node* RemovePackage(volatile List& list, Node* node,
                    Node* volatile& tail, volatile unsigned& count) {
    if (node == nullptr) {
        return node;
    }
    auto* const fields = static_cast<volatile Node*>(node);
    if (node == list.head) {
        list.head = fields->next;
    }
    if (node == tail) {
        tail = fields->previous;
    }
    Node* const before = fields->previous;
    if (before != nullptr) {
        static_cast<volatile Node*>(before)->next = fields->next;
    }
    Node* const after = fields->next;
    if (after != nullptr) {
        static_cast<volatile Node*>(after)->previous = fields->previous;
    }
    StoreWord(node, 4, 0xabadcafeu);
    StoreWord(node, 8, 0xabadcafeu);
    count = count - 1u;
    return node;
}

template <class Function>
Function* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Function*>(
        (*static_cast<void***>(object))[offset / 4]);
}

struct LibraryReference {
    unsigned unk_00;
    LibraryReference* next;
    unsigned unk_08;
    unsigned unk_0c;
    int hash;
};
static_assert(offsetof(LibraryReference, hash) == 0x10);

struct IdleVisit {
    FEngine* engine;
    FEPackage* package;
    unsigned table;
    volatile bool armed;
};

void VisitIdlePackage(void* payload) {
    auto& scope = *static_cast<IdleVisit*>(payload);
    static_cast<volatile FEPackage*>(scope.package)->flag_15 = 1;
    scope.package->VisitObjects(&scope.table);
    stl::UnlinkAndPoison(&scope.engine->idlePackages,
                        reinterpret_cast<unsigned*>(scope.package));
}

void ResetIdleVisitor(void* payload) {
    auto& scope = *static_cast<IdleVisit*>(payload);
    if (scope.armed) {
        scope.armed = false;
        *static_cast<volatile unsigned*>(&scope.table) =
            NFS_AT(rdata_0089B05C, 8);
    }
}

}  // namespace

FELibraryPackage* FEngine::FindLibraryByHash(int hash) {
    auto* node = static_cast<volatile FEngine*>(this)->libraryPackages.head;
    while (node != nullptr) {
        auto* const fields = static_cast<volatile FELibraryPackage*>(node);
        const unsigned address =
            reinterpret_cast<unsigned>(fields->nameStorage) + 2u;
        unsigned value = ~0u;
        if (address != 0) {
            const char* text = reinterpret_cast<const char*>(address);
            char c = *text;
            while (c != 0) {
                if (c >= 'a' && c <= 'z') {
                    c = static_cast<char>(c - 32);
                }
                value = value * 0x21u + static_cast<unsigned char>(c);
                c = text[1];
                ++text;
            }
        }
        if (std::bit_cast<int>(value) == hash) {
            return node;
        }
        node = fields->next;
    }
    return nullptr;
}

FELibraryPackage* FEngine::FindLibraryByName(const char* name) {
    if (name[1] == ':') {
        name += 2;
    }
    return FindLibraryByHash(
        std::bit_cast<int>(str::HashUpperUnsigned(name)));
}

FEPackage* FEngine::FindIdlePackage(const char* name) {
    return static_cast<FEPackage*>(FEPackageList::FindNamedNode(
        name, static_cast<volatile FEngine*>(this)->idlePackages.head));
}

FEPackage* FEngine::AddIdlePackage(FEPackage* package) {
    auto& list = static_cast<volatile FEngine*>(this)->idlePackages;
    return AppendPackage(list, package, list.field_c, list.field_4);
}

FEPackage* FEngine::RemoveIdlePackage(FEPackage* package) {
    auto& list = static_cast<volatile FEngine*>(this)->idlePackages;
    return RemovePackage(list, package, list.field_c, list.field_4);
}

FELibraryPackage* FEngine::AddLibraryPackage(FELibraryPackage* package) {
    auto& list = static_cast<volatile FEngine*>(this)->libraryPackages;
    return AppendPackage(list, package, list.tail, list.count);
}

FELibraryPackage* FEngine::RemoveLibraryPackage(FELibraryPackage* package) {
    auto& list = static_cast<volatile FEngine*>(this)->libraryPackages;
    return RemovePackage(list, package, list.tail, list.count);
}

void FEngine::UnloadLibraryPackage(FELibraryPackage* package) {
    using Claim = unsigned char NFS_THISCALL(void*, void*);
    using Notify = void NFS_THISCALL(void*, void*, unsigned, unsigned);
    using Delete = void NFS_THISCALL(void*, int);
    auto* const fields = static_cast<volatile FEngine*>(this);
    void* manager = fields->field_108;
    if (Slot<Claim>(manager, 0x14)(manager, package) == 0) {
        return;
    }
    RemoveLibraryPackage(package);
    unsigned char destroy = 1;
    manager = fields->field_108;
    if (manager != nullptr) {
        destroy = Slot<Claim>(manager, 0x10)(manager, package);
    }
    manager = fields->field_108;
    if (manager != nullptr) {
        auto* const packageFields = static_cast<volatile FELibraryPackage*>(package);
        const unsigned second = packageFields->field_68;
        Notify* const notify = Slot<Notify>(manager, 8);
        const unsigned first = packageFields->field_64;
        notify(manager, package, first, second);
    }
    if (destroy != 0 && package != nullptr) {
        Slot<Delete>(package, 0)(package, 1);
    }
}

unsigned char FEngine::UnloadPackage(FEPackage* package) {
    auto* const fields = static_cast<volatile FEngine*>(this);
    auto* found = fields->activePackages.head;
    while (found != nullptr && found != package) {
        found = static_cast<volatile FEPackage*>(found)->next;
    }
    if (found == nullptr) {
        return 0;
    }

    using Ask = unsigned char NFS_THISCALL(void*, void*);
    using Notify = void NFS_THISCALL(void*, void*, unsigned, unsigned);
    using Delete = void NFS_THISCALL(void*, int);
    void* const owner = fields->field_108;
    const unsigned char dispose = owner != nullptr
        ? Slot<Ask>(owner, 0x10)(owner, package) : 1;
    auto* again = fields->activePackages.head;
    while (again != nullptr && again != package) {
        again = static_cast<volatile FEPackage*>(again)->next;
    }
    if (again == package) {
        stl::UnlinkAndPoison(&activePackages,
                            reinterpret_cast<unsigned*>(package));
    }

    auto* entry = fields->packageCommands.head;
    while (entry != nullptr) {
        auto* const command = static_cast<volatile FEnginePackageCommand*>(entry);
        auto* const next = command->next;
        if (command->subject == package) {
            RemovePackage(fields->packageCommands, entry,
                          fields->packageCommands.tail,
                          fields->packageCommands.count);
            Slot<Delete>(entry, 0)(entry, 1);
        }
        entry = next;
    }

    auto* const packageFields = static_cast<volatile FEPackage*>(package);
    if (packageFields->flag_15 != 0) {
        AddIdlePackage(package);
        return 1;
    }
    auto* link = static_cast<LibraryReference*>(packageFields->field_7c);
    while (link != nullptr) {
        auto* const reference = static_cast<volatile LibraryReference*>(link);
        auto* const kept = FindLibraryByHash(reference->hash);
        if (kept != nullptr) {
            auto* const keptFields = static_cast<volatile FELibraryPackage*>(kept);
            const int left = std::bit_cast<int>(
                std::bit_cast<unsigned>(keptFields->references) - 1u);
            if (left > 0) {
                keptFields->references = left;
            } else {
                UnloadLibraryPackage(kept);
            }
        }
        link = reference->next;
    }

    void* const teller = fields->field_108;
    if (teller != nullptr) {
        const unsigned second = packageFields->field_68;
        Notify* const notify = Slot<Notify>(teller, 8);
        const unsigned first = packageFields->field_64;
        notify(teller, package, first, second);
    }
    if (dispose != 0) {
        Slot<Delete>(package, 0)(package, 1);
    }
    return 1;
}

FEPackage* FEngine::LoadPackage(void* image, unsigned word) {
    // Only these eleven build-context words are initialized in the native body.
    PackageReader context;
    volatile unsigned* const words = reinterpret_cast<volatile unsigned*>(&context);
    words[1] = 0;
    words[0] = 0;
    words[3] = 0;
    words[5] = 0;
    words[4] = 0;
    words[12] = 0;
    words[13] = 0;
    words[17] = 0;
    words[16] = 0;
    words[19] = 0;
    words[18] = 0;
    auto* const fields = static_cast<volatile FEngine*>(this);
    const unsigned second = fields->field_3;
    const unsigned first = fields->field_2;
    void* const owner = fields->field_108;
    return static_cast<FEPackage*>(context.Build(
        image, owner, this, static_cast<unsigned char>(first),
        static_cast<unsigned char>(second), static_cast<unsigned char>(word)));
}

FEPackage* FEngine::FindOrLoadLeaf(const char* path, unsigned char kind,
                                  void* payload) {
    auto* const fields = static_cast<volatile FEngine*>(this);
    FEPackage* entry = FindIdlePackage(path);
    if (entry == nullptr) {
        signed char left = static_cast<signed char>(TextLength(path));
        const char* name = path + left - 1;
        char c = *name;
        if (c != '/') {
            for (;;) {
                if (c == '\\' || left <= 0) {
                    break;
                }
                c = name[-1];
                --name;
                --left;
                if (c == '/') {
                    break;
                }
            }
        }
        if (left != 0) {
            ++name;
        }
        entry = FindIdlePackage(name);
    }

    if (entry != nullptr) {
        IdleVisit scope{this, entry, NFS_AT(rdata_008A2C68, 0x18), true};
        platform::RunWithRuntimeCleanup(
            VisitIdlePackage, ResetIdleVisitor, &scope);
    } else {
        using Produce = void* NFS_THISCALL(void*, const char*, void**,
                                           unsigned char*);
        void* const maker = fields->field_108;
        // Retain the pre-existing initialized output-slot contract here.
        void* made = nullptr;
        unsigned char owned = 0;
        void* const produced = Slot<Produce>(maker, 0)(maker, path, &made, &owned);
        if (produced == nullptr) {
            return nullptr;
        }
        entry = LoadPackage(produced, 0);
        if (owned != 0) {
            ::nfs::memory::runtime::Release(made);
        }
        if (entry == nullptr) {
            return nullptr;
        }
    }

    auto* const package = static_cast<volatile FEPackage*>(entry);
    package->messageMask = reinterpret_cast<unsigned>(payload);
    package->sortKey = kind;
    package->field_14 = fields->field_0;
    void* const owner = fields->field_108;
    if (owner != nullptr) {
        using Offer = void NFS_THISCALL(void*, void*);
        Slot<Offer>(owner, 0xc)(owner, entry);
    }
    activePackages.InsertSorted(entry);
    return entry;
}

}  // namespace nfs::frontend
