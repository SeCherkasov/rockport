#include "game/frontend/engine/fengine.h"
#include "game/memory/runtime_memory.h"
#include "game/string/formatting/formatter.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::stl {
void NFS_THISCALL UnlinkAndPoison(void* list, unsigned* node);
}
namespace nfs::frontend {
void NFS_THISCALL ApplyTextCommands_5bbc00(
    void* self, void* block, void* owner, void* widget, int extra);
void NFS_THISCALL DispatchCommand_5beaa0(
    void* self, void* command, void* context, void* subject, void* extra);

namespace {

template <class Function>
Function* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Function*>(
        (*static_cast<void***>(object))[offset / 4]);
}

template <class Node>
Node* LinkQueueNode(volatile FEngineList<Node>& list, Node* node) {
    auto* const fields = static_cast<volatile Node*>(node);
    Node* const cursor = list.tail;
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
    return cursor;
}

template <class Node>
void PopQueueHead(volatile FEngineList<Node>& list, Node* node) {
    auto* const fields = static_cast<volatile Node*>(node);
    list.head = fields->next;
    if (node == list.tail) {
        list.tail = fields->previous;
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
    list.count = list.count - 1u;
}

struct CommandBlock {
    unsigned unk_00;
    CommandBlock* next;
    unsigned unk_08;
    void* key;
};
struct CommandEntry {
    void* key;
    unsigned unk_04;
    unsigned count;
    void** items;
};
static_assert(offsetof(CommandBlock, key) == 0xc);
static_assert(sizeof(CommandEntry) == 0x10);

void RunCommands(FEngine* engine, FEPackage* row, FEngineMessage* message) {
    auto* found = static_cast<CommandBlock*>(
        static_cast<volatile FEPackage*>(row)->field_5c);
    const int extra = static_cast<int>(reinterpret_cast<unsigned>(
        static_cast<volatile FEngineMessage*>(message)->extra));
    void* const wanted = static_cast<volatile FEngineMessage*>(message)->key;
    if (found == nullptr) {
        return;
    }
    while (static_cast<volatile CommandBlock*>(found)->key != wanted) {
        found = static_cast<volatile CommandBlock*>(found)->next;
        if (found == nullptr) {
            return;
        }
    }
    ApplyTextCommands_5bbc00(engine, found, nullptr, row, extra);
}

void FeedEntries(FEngine* engine, FEPackage* row, FEngineMessage* message) {
    auto* const fields = static_cast<volatile FEPackage*>(row);
    const unsigned count = fields->field_6c;
    if (count == 0) {
        return;
    }
    const unsigned table = reinterpret_cast<unsigned>(fields->field_70);
    void* const wanted = static_cast<volatile FEngineMessage*>(message)->key;
    unsigned index = 0;
    unsigned address = table;
    while (reinterpret_cast<volatile CommandEntry*>(address)->key != wanted) {
        ++index;
        address += 0x10u;
        if (index >= count) {
            return;
        }
    }
    auto* const entry = reinterpret_cast<volatile CommandEntry*>(
        table + index * 0x10u);
    if (entry == nullptr) {
        return;
    }
    const unsigned items = entry->count;
    if (items == 0) {
        return;
    }
    for (unsigned item = 0; item != items; ++item) {
        void* const extra = static_cast<volatile FEngineMessage*>(message)->extra;
        void* const command = entry->items[item];
        DispatchCommand_5beaa0(engine, command, row, wanted, extra);
    }
}

unsigned char CommandFlags(FEnginePackageCommand* command) {
    return *reinterpret_cast<volatile unsigned char*>(&command->flags);
}

void MovePackageBits(FEngine* engine, FEPackage* subject, FEPackage* target,
                     unsigned mask) {
    auto* const source = static_cast<volatile FEPackage*>(subject);
    const unsigned standing = source->messageMask;
    const unsigned moved = standing & mask;
    source->messageMask = ~moved & standing;
    auto* const destination = static_cast<volatile FEPackage*>(target);
    destination->messageMask = destination->messageMask | moved;
    engine->QueueMessage(reinterpret_cast<void*>(0x334c5493u), nullptr, target,
                         reinterpret_cast<void*>(0xfffffffcu),
                         reinterpret_cast<void*>(mask));
}

}  // namespace

unsigned FEngine::QueueMessage(void* first, void* second, void* third,
                               void* fourth, void* fifth) {
    void* const block = ::nfs::memory::runtime::Allocate(0x20u);
    FEngineMessage* node = nullptr;
    if (block != nullptr) {
        StoreWord(block, 4, 0xabadcafeu);
        StoreWord(block, 8, 0xabadcafeu);
        static_cast<volatile FEngineMessage*>(block)->table =
            NFS_AT(rdata_008A2C68, 0x28);
        node = static_cast<FEngineMessage*>(block);
    }
    node = Opaque(node);
    auto* const message = static_cast<volatile FEngineMessage*>(node);
    message->subject = static_cast<FEPackage*>(third);
    message->key = first;
    message->name = second;
    message->command = reinterpret_cast<unsigned>(fourth);
    message->extra = fifth;

    auto* const fields = static_cast<volatile FEngine*>(this);
    if (fields->field_524e != 0) {
        void* const listener = fields->field_108;
        using Notify = void NFS_THISCALL(void*, void*, void*, void*, void*, void*);
        Slot<Notify>(listener, 0x54)(listener, first, second, third, fourth, fifth);
    }
    auto* const cursor = LinkQueueNode(fields->messages, node);
    const bool sameCursor = fields->messages.tail == cursor;
    const unsigned nextCount = fields->messages.count + 1u;
    if (sameCursor) {
        fields->messages.tail = node;
    }
    fields->messages.count = nextCount;
    return nextCount;
}

void FEngine::QueuePackagePop() {
    QueuePackageCommand(1u, 0u, 0u);
}

void FEngine::QueuePackageCommand(unsigned tag, unsigned rank, unsigned extra) {
    auto* const fields = static_cast<volatile FEngine*>(this);
    FEPackage* owner = nullptr;
    for (auto* scan = fields->activePackages.field_c; scan != nullptr;
         scan = static_cast<volatile FEPackage*>(scan)->previous) {
        if (static_cast<volatile FEPackage*>(scan)->messageMask != 0) {
            owner = scan;
            break;
        }
    }
    auto* node = static_cast<FEnginePackageCommand*>(
        ::nfs::memory::runtime::Allocate(0x20u));
    if (node != nullptr) {
        StoreWord(node, 4, 0xabadcafeu);
        StoreWord(node, 8, 0xabadcafeu);
        StoreWord(node, 0xc, 0);
        StoreWord(node, 0x10, 0);
        StoreWord(node, 0, NFS_AT(rdata_008A2C68, 0x14));
        StoreWord(node, 0x14, 0);
        StoreWord(node, 0x18, 0);
        StoreWord(node, 0x1c, 0);
    } else {
        // Allocation failure still reaches the native writes through null.
        node = Opaque(node);
    }
    auto* const command = static_cast<volatile FEnginePackageCommand*>(node);
    command->subject = owner;
    if (owner != nullptr) {
        auto* const package = static_cast<volatile FEPackage*>(owner);
        unsigned taken = rank;
        if (taken == 0) {
            taken = package->messageMask;
        }
        command->mask = taken;
        package->savedMessageMask = package->messageMask;
        package->messageMask = 0;
    } else {
        FEnginePackageCommand* flagged = nullptr;
        for (auto* scan = fields->packageCommands.tail; scan != nullptr;
             scan = static_cast<volatile FEnginePackageCommand*>(scan)->previous) {
            if ((CommandFlags(scan) & 2u) != 0) {
                flagged = scan;
                break;
            }
        }
        if (flagged != nullptr) {
            command->mask = rank != 0 ? rank
                : static_cast<volatile FEnginePackageCommand*>(flagged)->mask;
        } else {
            command->mask = rank != 0 ? rank : 0xffu;
        }
    }
    command->flags = tag;
    using SetUp = void NFS_THISCALL(void*, unsigned);
    CodeAt<SetUp>(0x005b59c0u)(node, extra);

    auto* const cursor = LinkQueueNode(fields->packageCommands, node);
    const bool sameCursor = fields->packageCommands.tail == cursor;
    const unsigned count = fields->packageCommands.count;
    if (sameCursor) {
        fields->packageCommands.tail = node;
    }
    fields->packageCommands.count = count + 1u;
}

FEnginePackageCommand* FEngine::QueuePackageBits(FEPackage* owner, char flagged,
                                                 unsigned mask) {
    ::nfs::str::format::PrintfFormatter::PrintStandard(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A2D18, 4)));
    auto* node = static_cast<FEnginePackageCommand*>(
        ::nfs::memory::runtime::Allocate(0x20u));
    if (node != nullptr) {
        StoreWord(node, 4, 0xabadcafeu);
        StoreWord(node, 8, 0xabadcafeu);
        StoreWord(node, 0xc, 0);
        StoreWord(node, 0x10, 0);
        StoreWord(node, 0, NFS_AT(rdata_008A2C68, 0x14));
        StoreWord(node, 0x14, 0);
        StoreWord(node, 0x18, 0);
        StoreWord(node, 0x1c, 0);
    }
    node = Opaque(node);
    auto* const command = static_cast<volatile FEnginePackageCommand*>(node);
    command->subject = owner;
    command->mask = static_cast<volatile FEPackage*>(owner)->messageMask & mask;
    command->flags = flagged != 0 ? 8u : 4u;

    auto* const fields = static_cast<volatile FEngine*>(this);
    auto* const cursor = LinkQueueNode(fields->packageCommands, node);
    if (fields->packageCommands.tail == cursor) {
        fields->packageCommands.tail = node;
    }
    fields->packageCommands.count = fields->packageCommands.count + 1u;
    return node;
}

void FEngine::ProcessMessageQueue() {
    auto* const fields = static_cast<volatile FEngine*>(this);
    FEngineMessage* message = fields->messages.head;
    if (message == nullptr) {
        return;
    }
    stl::UnlinkAndPoison(&messages, reinterpret_cast<unsigned*>(message));
    if (message == nullptr) {
        return;
    }
    for (;;) {
        auto* const entry = static_cast<volatile FEngineMessage*>(message);
        if (fields->field_524e != 0) {
            void* const extra = entry->extra;
            void* const listener = fields->field_108;
            using Notify = void NFS_THISCALL(void*, void*, void*, void*, void*, void*);
            Notify* const notify = Slot<Notify>(listener, 0x58);
            void* const subject = entry->subject;
            void* const name = entry->name;
            void* const command = reinterpret_cast<void*>(entry->command);
            void* const key = entry->key;
            notify(listener, key, command, name, subject, extra);
        }
        const unsigned kind = entry->command;
        switch (kind) {
            case 0xfffffffbu:
            case 0xffffffffu: {
                const unsigned offset = kind == 0xfffffffbu ? 0x1c : 0x18;
                void* const subject = entry->subject;
                void* const listener = fields->field_108;
                using Notify = void NFS_THISCALL(void*, void*, void*, void*, void*);
                Notify* const notify = Slot<Notify>(listener, offset);
                void* const extra = entry->extra;
                void* const name = entry->name;
                void* const key = entry->key;
                notify(listener, key, name, extra, subject);
                break;
            }
            case 0xfffffffau: {
                const unsigned key = reinterpret_cast<unsigned>(entry->key);
                if (key == 0x59bed120u || key == 0x5d4ce32du) {
                    auto* const subject = static_cast<volatile FEPackage*>(entry->subject);
                    if (subject != nullptr) {
                        subject->unk_28 = key == 0x59bed120u ? 1 : 0;
                    }
                }
                break;
            }
            case 0u:
            case 0xfffffffeu: {
                const bool feedEntries = kind == 0;
                auto* row = fields->activePackages.head;
                while (row != nullptr) {
                    RunCommands(this, row, message);
                    if (feedEntries) {
                        FeedEntries(this, row, message);
                    }
                    row = static_cast<volatile FEPackage*>(row)->next;
                }
                break;
            }
            case 0xfffffffcu: {
                auto* row = fields->activePackages.head;
                if (row != nullptr) {
                    auto* const wanted = entry->subject;
                    while (row != wanted) {
                        row = static_cast<volatile FEPackage*>(row)->next;
                        if (row == nullptr) {
                            break;
                        }
                    }
                    if (row != nullptr) {
                        RunCommands(this, row, message);
                        FeedEntries(this, row, message);
                    }
                }
                break;
            }
            case 0xfffffffdu:
                RunCommands(this, entry->subject, message);
                break;
            default: {
                void* const extra = entry->extra;
                void* const key = entry->key;
                void* const subject = entry->subject;
                void* const command = reinterpret_cast<void*>(kind);
                DispatchCommand_5beaa0(this, command, subject, key, extra);
                break;
            }
        }
        using Delete = void* NFS_THISCALL(void*, int);
        Slot<Delete>(message, 0)(message, 1);
        message = fields->messages.head;
        if (message == nullptr) {
            return;
        }
        PopQueueHead(fields->messages, message);
    }
}

void FEngine::ProcessPackageCommands() {
    auto* const fields = static_cast<volatile FEngine*>(this);
    FEPackage* oldParent = nullptr;
    FEPackage* remembered = nullptr;
    for (;;) {
        auto* const message = fields->packageCommands.head;
        if (message == nullptr) {
            return;
        }
        PopQueueHead(fields->packageCommands, message);
        auto* const entry = static_cast<volatile FEnginePackageCommand*>(message);
        int depth;
        if (entry->subject != nullptr) {
            depth = static_cast<volatile FEPackage*>(entry->subject)->sortKey;
        } else {
            auto* candidate = fields->activePackages.field_c;
            while (candidate != nullptr) {
                if (static_cast<volatile FEPackage*>(candidate)->messageMask != 0) {
                    break;
                }
                candidate = static_cast<volatile FEPackage*>(candidate)->previous;
            }
            entry->subject = candidate;
            if (candidate != nullptr) {
                auto* const package = static_cast<volatile FEPackage*>(candidate);
                depth = package->sortKey;
                package->savedMessageMask = package->messageMask;
                static_cast<volatile FEPackage*>(entry->subject)->messageMask = 0;
            } else {
                depth = -1;
            }
        }
        const unsigned char flags = CommandFlags(message);
        if ((flags & 1u) != 0 && depth >= 0) {
            if ((flags & 2u) == 0) {
                auto* node = fields->activePackages.head;
                auto* const subject = entry->subject;
                auto* const past = static_cast<volatile FEPackage*>(subject)->parent;
                while (node != nullptr) {
                    auto* const package = static_cast<volatile FEPackage*>(node);
                    if (package->parent == subject) {
                        package->parent = past;
                    }
                    node = package->next;
                }
            } else {
                remembered = entry->subject;
                oldParent = static_cast<volatile FEPackage*>(remembered)->parent;
            }
            auto* const parent = static_cast<volatile FEPackage*>(entry->subject)->parent;
            if (parent != nullptr) {
                auto* const package = static_cast<volatile FEPackage*>(parent);
                package->messageMask = package->savedMessageMask;
            }
            UnloadPackage(entry->subject);
            --depth;
        }
        if ((CommandFlags(message) & 2u) != 0) {
            const unsigned char kind = static_cast<unsigned char>(
                static_cast<unsigned char>(depth) + 1u);
            void* const payload = reinterpret_cast<void*>(entry->mask);
            const char* const path = entry->name;
            auto* const leaf = FindOrLoadLeaf(path, kind, payload);
            bool rehome = false;
            if (leaf != nullptr) {
                if ((CommandFlags(message) & 1u) != 0) {
                    rehome = true;
                } else if (depth >= 0) {
                    static_cast<volatile FEPackage*>(leaf)->parent = entry->subject;
                }
            } else if ((CommandFlags(message) & 1u) != 0) {
                rehome = true;
            }
            if (rehome) {
                auto* const target = Opaque(leaf);
                static_cast<volatile FEPackage*>(target)->parent = oldParent;
                auto* node = fields->activePackages.head;
                while (node != nullptr) {
                    auto* const package = static_cast<volatile FEPackage*>(node);
                    if (package->parent == remembered) {
                        package->parent = target;
                    }
                    node = package->next;
                }
            }
        }
        if ((CommandFlags(message) & 4u) != 0) {
            auto* const subject = entry->subject;
            auto* const parent = static_cast<volatile FEPackage*>(subject)->parent;
            if (parent != nullptr) {
                MovePackageBits(this, subject, parent, entry->mask);
            }
        }
        if ((CommandFlags(message) & 8u) != 0) {
            auto* node = fields->activePackages.head;
            if (node != nullptr) {
                auto* const subject = entry->subject;
                while (static_cast<volatile FEPackage*>(node)->parent != subject) {
                    node = static_cast<volatile FEPackage*>(node)->next;
                    if (node == nullptr) {
                        break;
                    }
                }
                if (node != nullptr) {
                    MovePackageBits(this, subject, node, entry->mask);
                }
            }
        }
        using Delete = void NFS_THISCALL(void*, int);
        Slot<Delete>(message, 0)(message, 1);
    }
}

}  // namespace nfs::frontend
