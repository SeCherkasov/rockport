#include "game/audio/banks/aems_manager.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "game/containers/linked_list.h"
#include "game/memory/legacy/memory.h"
#include "game/runtime/exceptions/exception_object.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/fill.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct LengthFailure {
    str::GameString* message;
    alignas(4) unsigned char exception[0x28];
};

void ThrowQueueLength(void* payload) {
    auto& failure = *static_cast<LengthFailure*>(payload);
    auto* const exception = runtime::MessageException::Construct(
        failure.exception, failure.message, runtime::MessageExceptionKind::LengthError);
    runtime::RaiseCxxException(exception, runtime::MessageException::LengthErrorThrowInfo());
    __builtin_unreachable();
}

void ClearLengthMessage(void* payload) {
    static_cast<LengthFailure*>(payload)->message->Clear();
}

[[noreturn]] void QueueTooLong() {
    str::GameString message;
    auto* const fields = static_cast<volatile str::GameString*>(&message);
    fields->capacity = 0xf;
    fields->size = 0;
    fields->storage.inlineText[0] = 0;
    message.Assign(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008928F8)), 0x10);
    LengthFailure failure;
    failure.message = &message;
    // Native 86c550 destroys the completed temporary, including when the
    // exception's message copy or the throw itself unwinds this scope.
    platform::RunWithRuntimeCleanup(ThrowQueueLength, ClearLengthMessage, &failure);
    __builtin_unreachable();
}
}  // namespace

struct PendingLoadNodeEntry {
    static void* Create(const volatile containers::NodeValueArguments& arguments) {
        return PendingLoadNode::CreateArguments(arguments);
    }
};

__attribute__((naked)) void* NFS_STDCALL NewPendingLoadNode(void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; "
                 "lea 4(%%esp),%%esp; ret $12"
                 :: "i"(&PendingLoadNodeEntry::Create));
}

PendingLoadNode* PendingLoadNode::Create(PendingLoadNode* next,
                                         PendingLoadNode* previous,
                                         const AemsLoadRequest* request) {
    const volatile containers::NodeValueArguments arguments{next, previous, request};
    return CreateArguments(arguments);
}

PendingLoadNode* PendingLoadNode::CreateArguments(
    const volatile containers::NodeValueArguments& arguments) {
    auto* const node = static_cast<PendingLoadNode*>(
        memory::FastMem::Global().Allocate(sizeof(PendingLoadNode), nullptr));
    if (node == nullptr) return nullptr;
    auto* const fields = static_cast<volatile PendingLoadNode*>(node);
    void* const next = arguments.next;
    void* const previous = arguments.previous;
    fields->next = static_cast<PendingLoadNode*>(next);
    const auto* const request =
        static_cast<const volatile AemsLoadRequest*>(arguments.value);
    fields->prev = static_cast<PendingLoadNode*>(previous);
    // Member-wise construction deliberately leaves description+4 and the
    // padding after the placement byte untouched.
    fields->value.description.state = request->description.state;
    fields->value.description.keyLow = request->description.keyLow;
    fields->value.description.keyHigh = request->description.keyHigh;
    fields->value.description.keyHash = request->description.keyHash;
    fields->value.description.name = request->description.name;
    fields->value.description.folder = request->description.folder;
    fields->value.placement = request->placement;
    fields->value.asset = request->asset;
    fields->value.assetTag = request->assetTag;
    return node;
}

void PendingLoadNode::CopyRequest(AemsLoadRequest* destination) const {
    auto* const source = static_cast<const volatile PendingLoadNode*>(this);
    auto* const out = static_cast<volatile AemsLoadRequest*>(destination);
    out->description.state = source->value.description.state;
    out->description.keyLow = source->value.description.keyLow;
    out->description.keyHigh = source->value.description.keyHigh;
    out->description.keyHash = source->value.description.keyHash;
    out->description.name = source->value.description.name;
    out->description.folder = source->value.description.folder;
    out->placement = source->value.placement;
    out->asset = source->value.asset;
    out->assetTag = source->value.assetTag;
}

void PendingLoads::Initialize() {
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    fields->head = static_cast<PendingLoadNode*>(
        containers::NodeList::CreateRequiredSentinel(0x30));
    fields->count = 0;
}

void PendingLoads::Clear() {
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    PendingLoadNode* sentinel = fields->head;
    PendingLoadNode* node = static_cast<volatile PendingLoadNode*>(sentinel)->next;
    static_cast<volatile PendingLoadNode*>(sentinel)->next = sentinel;
    sentinel = fields->head;
    static_cast<volatile PendingLoadNode*>(sentinel)->prev = sentinel;
    fields->count = 0;
    while (node != fields->head) {
        PendingLoadNode* const next = static_cast<volatile PendingLoadNode*>(node)->next;
        memory::PoolFree(node, 0x30, nullptr);
        node = next;
    }
}

void PendingLoads::Destroy() {
    Clear();
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    PendingLoadNode* const sentinel = fields->head;
    if (sentinel != nullptr) {
        memory::PoolFree(sentinel, 0x30, nullptr);
    }
    fields->head = nullptr;
}

unsigned PendingLoads::IncreaseSize(unsigned amount) {
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    const unsigned size = fields->count;
    if (amount > 0x06666666u - size) {
        QueueTooLong();
    }
    const unsigned answer = size + amount;
    fields->count = answer;
    return answer;
}

void PendingLoads::Append(const AemsLoadRequest* request) {
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    PendingLoadNode* const where = fields->head;
    PendingLoadNode* const previous = static_cast<volatile PendingLoadNode*>(where)->prev;
    // The finite factory initializes links and copies the partial request.
    // Native has no rollback credit between allocation and IncreaseSize.
    auto* const node = PendingLoadNode::Create(where, previous, request);
    IncreaseSize(1);
    static_cast<volatile PendingLoadNode*>(where)->prev = node;
    PendingLoadNode* const before = static_cast<volatile PendingLoadNode*>(node)->prev;
    static_cast<volatile PendingLoadNode*>(before)->next = node;
}

void PendingLoads::RemoveMatching(const AemsLoadRequest* request) {
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    auto* const key = static_cast<const volatile AemsLoadRequest*>(request);
    PendingLoadNode* const sentinel = fields->head;
    PendingLoadNode* node = static_cast<volatile PendingLoadNode*>(sentinel)->next;
    while (node != sentinel) {
        auto* const item = static_cast<volatile PendingLoadNode*>(node);
        if (item->value.asset != key->asset ||
            item->value.description.keyLow != key->description.keyLow ||
            item->value.description.keyHigh != key->description.keyHigh) {
            node = item->next;
            continue;
        }
        PendingLoadNode* const next = item->next;
        if (node != fields->head) {
            static_cast<volatile PendingLoadNode*>(item->prev)->next = next;
            static_cast<volatile PendingLoadNode*>(item->next)->prev = item->prev;
            memory::PoolFree(node, 0x30, nullptr);
            fields->count = fields->count - 1u;
        }
        node = next;
    }
}

void PendingLoads::RemoveRelated(unsigned first, unsigned second,
                                 unsigned third, unsigned fourth) {
    static_cast<void>(third);
    static_cast<void>(fourth);
    // Native uses one frame cell before the 32-entry scratch table. Preserve
    // that address for the zero-match second pass, without forming table-1.
    void* seen[0x21];
    void** const table = seen + 1;
    ::nfs::ZeroWordsBlock(table, 0x20);
    AemsLoadRequest copy;
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    unsigned taken = 0;
    for (;;) {
        PendingLoadNode* const sentinel = fields->head;
        PendingLoadNode* node = static_cast<volatile PendingLoadNode*>(sentinel)->next;
        bool removed = false;
        while (node != sentinel) {
            node->CopyRequest(&copy);
            seen[0] = reinterpret_cast<void*>(copy.assetTag);
            auto* const item = static_cast<volatile PendingLoadNode*>(node);
            if (item->value.description.keyLow == first && item->value.description.keyHigh == second) {
                // 4ca32d captures this before RemoveMatching can free node.
                void* const asset = item->value.asset;
                RemoveMatching(&copy);
                table[taken] = asset;
                taken += 1;
                removed = true;
                break;
            }
            node = item->next;
        }
        if (!removed) {
            break;
        }
    }

    unsigned cursor = taken;
    int remaining = __builtin_bit_cast(int, taken);
    for (;;) {
        PendingLoadNode* const sentinel = fields->head;
        PendingLoadNode* node = static_cast<volatile PendingLoadNode*>(sentinel)->next;
        bool removed = false;
        if (node != sentinel) {
            void* const mark = seen[cursor];
            do {
                node->CopyRequest(&copy);
                seen[0] = reinterpret_cast<void*>(copy.assetTag);
                if (mark == static_cast<volatile PendingLoadNode*>(node)->value.asset) {
                    RemoveMatching(&copy);
                    removed = true;
                    break;
                }
                node = static_cast<volatile PendingLoadNode*>(node)->next;
            } while (node != sentinel);
        }
        if (removed) {
            continue;
        }
        remaining = __builtin_bit_cast(int, static_cast<unsigned>(remaining) - 1u);
        if (remaining <= 0) {
            break;
        }
        cursor -= 1;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c6cb0, nfs::audio::NewPendingLoadNode);
NFS_DIAGNOSTIC_CODE(0x004c6cb0, nfs::audio::NewPendingLoadNode);
