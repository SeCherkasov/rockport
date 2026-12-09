#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/message/queues/input_mapping.h"
#include "game/attrib/keys/nameindex.h"
#include "core/hash.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <new>

namespace nfs::attrib { void NFS_THISCALL CursorRelease(EntryCursor* self); }
namespace nfs::math { float InverseLerp_401ae0(float value, float low, float high); }
namespace nfs::message {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

using ::nfs::attrib::CollectionHandle;
using ::nfs::attrib::Collection;
using ::nfs::attrib::EntryCursor;

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The table of names and how far the walk goes. 0x8A is the same bound
// 0x00626CF0 hands back for a name that is not in the table.
constexpr auto kNameTable = NFS_DATA_LOCATION(bss_009203C8);
constexpr unsigned kNameCount = 0x8au;

// The channel's count of entries, virtual, slot 0x14 of its table. The object
// goes in ecx: `mov edx,[ebx]; mov ecx,ebx; call [edx+0x14]` at 0x00647ACF.
using CountFn = int NFS_THISCALL(void* self);
constexpr unsigned kCountSlot = 0x14u;

// The channel's array of entries: sixteen bytes each, the key at +0x04.
constexpr unsigned kEntriesAt = 0x18u;
constexpr unsigned kEntryStride = 0x10u;

// -1.0f as the original writes it -- an immediate, not a float constant.
constexpr unsigned kNegativeOne = 0xbf800000u;

int ChannelCount(void* channel) {
    void* const table = *reinterpret_cast<void**>(channel);
    CountFn* const count = At<CountFn*>(table, kCountSlot);
    return count(channel);
}

InputBinding* MakeSentinel() {
    auto* const node = static_cast<InputBinding*>(memory::PoolAlloc(sizeof(InputBinding), nullptr));
    if (node != nullptr) node->next = node;
    node->previous = node;
    return node;
}
InputBinding* MakeBinding(InputBinding* next, InputBinding* previous, const unsigned* words) {
    auto* const node = static_cast<InputBinding*>(memory::PoolAlloc(sizeof(InputBinding), nullptr));
    if (node != nullptr) {
        node->next = next;
        node->previous = previous;
        for (unsigned index = 0; index < 7; ++index) StoreWord(node, 8u + index * 4u, words[index]);
    }
    return node;
}
}  // namespace

InputMapping* InputMapping::Construct(void* storage, void* channel, Collection* collection) {
    auto* const input_mapping = ::new (storage) InputMapping;
    input_mapping->sentinel = MakeSentinel();
    input_mapping->size = 0u;

    if (collection == nullptr) {
        return input_mapping;
    }

    CollectionHandle handle;
    ::nfs::attrib::HandleInit(&handle, collection, 0u, nullptr);
    // A collection with no instance data of its own reads its values out of
    // the shared block of zeros, the same one an absent attribute answers
    // with. 0x00647A1F.
    if (handle.base == 0u) {
        handle.base = reinterpret_cast<unsigned>(::nfs::attrib::kDefaultValue);
    }

    for (unsigned name = 0u; name < kNameCount; ++name) {
        const char* const text = ::nfs::attrib::NameIndex::FindName(
            ::nfs::OpaqueAt<::nfs::attrib::NameIndex>(NFS_LOCATION_ADDRESS(kNameTable)), static_cast<int>(name));
        if (text == nullptr) {
            continue;
        }

        EntryCursor cursor;
        ::nfs::attrib::HandleFindCursor(&handle, &cursor,
                                        ::nfs::HashString(text));
        const unsigned count = ::nfs::attrib::CursorGetCount(&cursor);

        for (unsigned index = 0u; index < count; ++index) {
            // The original inlines the fast path of CursorGetValuePtr here:
            // a cursor that already holds the value answers it, but only for
            // index zero, and the out-of-line call is made only when the
            // cursor holds nothing. 0x00647A90..0x00647AB3.
            void* element;
            if (cursor.value == nullptr) {
                element = ::nfs::attrib::CursorGetValuePtr(
                    &cursor, static_cast<int>(index));
            } else {
                element = (index == 0u) ? cursor.value : nullptr;
            }
            if (element == nullptr) {
                element = ::nfs::attrib::kDefaultValue;
            }

            // The element's name is only ever tested, never used: an element
            // without one, or with an empty one, is not a trigger.
            const char* const label = At<const char*>(element, 0x0c);
            if (label == nullptr || label[0] == '\0') {
                continue;
            }

            if (ChannelCount(channel) <= 0) {
                continue;
            }

            // Which of the channel's entries this trigger names. The three
            // guards inside the walk are the accessor MSVC inlined into it --
            // a negative offset, an index past the count, and a null array --
            // and the first of them cannot fire, because the offset starts at
            // zero and only grows.
            const unsigned key = At<unsigned>(element, 0x08);
            int found = -1;
            int position = 0;
            unsigned offset = 0u;
            for (;;) {
                if (static_cast<int>(offset) >= 0 &&
                    position < ChannelCount(channel)) {
                    unsigned char* const entry =
                        reinterpret_cast<unsigned char*>(
                            reinterpret_cast<unsigned>(
                                At<unsigned char*>(channel, kEntriesAt)) +
                            offset);
                    if (entry != nullptr && At<unsigned>(entry, 0x04) == key) {
                        found = position;
                        break;
                    }
                }
                ++position;
                offset += kEntryStride;
                if (position >= ChannelCount(channel)) {
                    break;
                }
            }

            // 0x00647B11. The original tests the index against -1 before it
            // builds anything; the test cannot fail on this path, and it is
            // kept because it is what stands there.
            if (found == -1) {
                continue;
            }

            const unsigned record[7] = {
                At<unsigned>(element, 0x10), At<unsigned>(element, 0x14),
                At<unsigned>(element, 0x18), name,
                static_cast<unsigned>(found), kNegativeOne,
                kNegativeOne,
            };

            // push_back, spelled the way the original spells it: the node is
            // built with the head as its next and the head's old previous as
            // its previous, the size goes up, and then the two links that
            // point at the new node are fixed.
            InputBinding* const head = input_mapping->sentinel;
            InputBinding* const node = MakeBinding(head, head->previous, record);
            ++input_mapping->size;
            head->previous = node;
            node->previous->next = node;
        }

        ::nfs::attrib::CursorRelease(&cursor);
    }

    ::nfs::attrib::HandleRelease(&handle);
    return input_mapping;
}

void InputMapping::Clear() {
    InputBinding* const head = sentinel;
    InputBinding* node = head->next;
    head->next = head;
    sentinel->previous = sentinel;
    size = 0;
    while (node != sentinel) {
        InputBinding* const next = node->next;
        memory::PoolFree(node, sizeof(InputBinding), nullptr);
        node = next;
    }
}
void InputMapping::Destroy() {
    Clear();
    InputBinding* const head = sentinel;
    if (head != nullptr) memory::PoolFree(head, sizeof(InputBinding), nullptr);
    sentinel = nullptr;
    memory::PoolFree(this, sizeof(InputMapping), nullptr);
}
void InputMapping::ResetValues() {
    InputBinding* node = sentinel->next;
    while (node != sentinel) {
        StoreWord(node, offsetof(InputBinding, previousValue), 0xbf800000u);
        StoreWord(node, offsetof(InputBinding, currentValue), 0xbf800000u);
        node = node->next;
    }
}
void InputMapping::RefreshValues(void* device) {
    InputBinding* node = sentinel->next;
    while (node != sentinel) {
        const int index = node->deviceIndex;
        unsigned address = 0;
        if (index >= 0 && index < ChannelCount(device)) {
            address = At<unsigned>(device, 0x18) + (static_cast<unsigned>(index) << 4);
        }
        if (address == 0) {
            node->previousValue = -1.0f;
            node->currentValue = -1.0f;
        } else {
            void* const entry = reinterpret_cast<void*>(address);
            switch (node->kind) {
            case 0:
                node->currentValue = static_cast<float>(math::InverseLerp_401ae0(
                    *At<const float*>(entry, 0xc), node->lowerThreshold,
                    static_cast<float>(static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - node->upperDeadzone)));
                break;
            case 1:
            case 2:
                node->currentValue = *At<const float*>(entry, 0xc) >= NFS_OBJ(sharedGeneralHalf) ? 1.0f : 0.0f;
                break;
            case 3:
            case 4:
                node->currentValue = *At<const float*>(entry, 0xc) >= node->lowerThreshold ? 1.0f : 0.0f;
                break;
            default:
                break;
            }
        }
        node = node->next;
    }
}

void* NFS_THISCALL InputMapping_InputMapping(void* self, void* device, Collection* collection) {
    return InputMapping::Construct(self, device, collection);
}
}
NFS_BIND_CODE(0x006479d0, nfs::message::InputMapping_InputMapping);
NFS_DIAGNOSTIC_CODE(0x006479d0, nfs::message::InputMapping_InputMapping);
