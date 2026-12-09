#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/packages/package_reader.h"
#include "game/frontend/scripts/fescript.h"
#include "game/frontend/scripts/script_events.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

namespace {
using namespace package_reading;
using Pool = void* NFS_THISCALL(void*);

unsigned Word(const void* pointer, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<unsigned>(pointer) + offset);
}
unsigned Half(const void* pointer, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned short*>(
        reinterpret_cast<unsigned>(pointer) + offset);
}
void MergeLow24(volatile Track* track, unsigned value) {
    const unsigned old = track->packed;
    track->packed = old ^ ((value ^ old) & 0x00ffffffu);
}

struct ScriptList {
    unsigned table;
    unsigned count;
    Script* head;
    Script* tail;
};
struct TrackDefault {
    unsigned char unk_00[0x14];
    unsigned char kind;
    unsigned char unk_15[3];
    unsigned char size;
    unsigned char unk_19[3];
    int offset;
};
static_assert(sizeof(ScriptList) == 0x10);
static_assert(offsetof(TrackDefault, offset) == 0x1c);

void AppendKey(volatile Track* track, Key* node) {
    auto* const fields = static_cast<volatile Key*>(node);
    auto* const tail = reinterpret_cast<Key*>(track->tail);
    if (tail != nullptr) {
        auto* const tailFields = static_cast<volatile Key*>(tail);
        Key* const before = tailFields->next;
        fields->next = before;
        if (before != nullptr) {
            static_cast<volatile Key*>(before)->previous = node;
        }
        fields->previous = tail;
        tailFields->next = node;
    } else {
        auto* const head = reinterpret_cast<Key*>(track->head);
        fields->next = head;
        if (head != nullptr) {
            static_cast<volatile Key*>(head)->previous = node;
        }
        fields->previous = nullptr;
        track->head = reinterpret_cast<unsigned char*>(node);
    }
    if (reinterpret_cast<Key*>(track->tail) == tail) {
        track->tail = reinterpret_cast<unsigned char*>(node);
    }
}

void AppendScript(volatile ScriptList* list, Script* script) {
    auto* const fields = static_cast<volatile Script*>(script);
    Script* const tail = list->tail;
    if (tail != nullptr) {
        auto* const tailFields = static_cast<volatile Script*>(tail);
        Script* const before = tailFields->next;
        fields->next = before;
        if (before != nullptr) {
            static_cast<volatile Script*>(before)->previous = script;
        }
        fields->previous = tail;
        tailFields->next = script;
    } else {
        Script* const head = list->head;
        fields->next = head;
        if (head != nullptr) {
            static_cast<volatile Script*>(head)->previous = script;
        }
        fields->previous = nullptr;
        list->head = script;
    }
    if (list->tail == tail) {
        list->tail = script;
    }
    list->count = list->count + 1u;
}
}  // namespace

bool PackageReader::ReadScripts(unsigned char* chunk, unsigned length) {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const end = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(chunk) + length);
    Script* script = nullptr;
    Track* track = nullptr;
    unsigned index = ~0u;
    unsigned offset = 0;
    while (chunk < end) {
        switch (Half(chunk, 0)) {
        case 0x5645: {
            unsigned count = Half(chunk, 2) / 12u;
            FEEventArray::Resize(
                &reinterpret_cast<FEScript*>(script)->EventStorage(), count);
            volatile unsigned* target = static_cast<volatile Script*>(script)->events;
            const volatile unsigned* source =
                reinterpret_cast<const volatile unsigned*>(chunk + 4);
#pragma GCC unroll 0
            do {
                target[0] = source[0];
                target[1] = source[1];
                target[2] = source[2];
                target += 3;
                source += 3;
            } while (--count != 0);
            break;
        }
        case 0x4953: {
            using FindScript = void* NFS_THISCALL(void*, unsigned);
            script = static_cast<Script*>(FEObject::FindScriptStorage(
                static_cast<FEObject*>(fields->currentObject),
                reinterpret_cast<const void*>(Word(chunk, 4))));
            track = nullptr;
            break;
        }
        case 0x4946: {
            ++index;
            const unsigned address = reinterpret_cast<unsigned>(
                static_cast<volatile Script*>(script)->tracks) + index * 0x38u;
            track = reinterpret_cast<Track*>(address);
            auto* const keyTrack = static_cast<volatile Track*>(track);
            keyTrack->kind = chunk[4];
            keyTrack->size = chunk[5];
            keyTrack->field_2 = chunk[6];
            keyTrack->field_3 = chunk[7];
            MergeLow24(keyTrack, Word(chunk, 8));
            reinterpret_cast<volatile unsigned char*>(track)[7] =
                static_cast<unsigned char>(offset);
            offset += keyTrack->size >> 2;
            break;
        }
        case 0x6154:
            if (script != nullptr) {
                static_cast<volatile Track*>(track)->field_3 = chunk[4];
            }
            break;
        case 0x6254: {
            const unsigned words = static_cast<volatile Track*>(track)->size >> 2;
            static_cast<volatile Track*>(track)->firstTime = Word(chunk, 4);
            if (words != 0) {
                volatile unsigned* target = reinterpret_cast<volatile unsigned*>(
                    reinterpret_cast<unsigned>(track) + 0x18u);
                const volatile unsigned* source =
                    reinterpret_cast<const volatile unsigned*>(chunk + 8);
                unsigned left = words;
#pragma GCC unroll 0
                do {
                    *target++ = *source++;
                } while (--left != 0);
            }
            break;
        }
        case 0x6353:
            static_cast<volatile Script*>(script)->field_18 = Word(chunk, 4);
            break;
        case 0x644b: {
            auto* const keyTrack = static_cast<volatile Track*>(track);
            const unsigned stride = keyTrack->size + 4u;
            const unsigned count = Half(chunk, 2) / stride;
            const unsigned words = (stride >> 2) - 1u;
            const unsigned char* key = chunk + 4;
            if (keyTrack->linked != 0) {
                StoreWord<void*>(track, 0x30, nullptr);
                StoreWord<void*>(track, 0x34, nullptr);
                keyTrack->linked = 0;
            }
            unsigned number = 0;
            do {
                Key* node;
                if (number != 0) {
                    node = static_cast<Key*>(CodeAt<Pool>(0x005bffe0u)(
                        reinterpret_cast<void*>(NFS_AT(bss_0091DD2C))));
                    if (node != nullptr) {
                        StoreWord(node, 4, 0xabadcafeu);
                        StoreWord(node, 8, 0xabadcafeu);
                        static_cast<volatile Key*>(node)->table =
                            NFS_AT(rdata_008A2C14, 0x10);
                    } else {
                        node = Opaque<Key*>(nullptr);
                    }
                } else {
                    node = reinterpret_cast<Key*>(
                        reinterpret_cast<unsigned>(track) + 8u);
                }
                static_cast<volatile Key*>(node)->time = Word(key, 0);
#pragma GCC unroll 0
                for (unsigned word = 0; word < words; ++word) {
                    volatile unsigned* const output =
                        reinterpret_cast<volatile unsigned*>(
                            reinterpret_cast<unsigned>(node) + 0x10u + word * 4u);
                    *output = Word(key, (word + 1u) * 4u);
                }
                if (number != 0) {
                    AppendKey(keyTrack, node);
                }
                key = reinterpret_cast<const unsigned char*>(
                    reinterpret_cast<unsigned>(key) + stride);
                ++number;
            } while (number < count);
            break;
        }
        case 0x6653:
            if (script != nullptr) {
                static_cast<volatile Script*>(script)->field_14 = Word(chunk, 4);
            }
            break;
        case 0x6c53:
            static_cast<volatile Script*>(script)->field_c = Word(chunk, 4);
            break;
        case 0x6853: {
            if (script == nullptr) {
                auto* const fresh = static_cast<Script*>(CodeAt<Pool>(0x005c1c40u)(
                    reinterpret_cast<void*>(NFS_AT(bss_0091DD0C))));
                auto* const entry = static_cast<volatile Script*>(fresh);
                entry->field_2c = 0;
                entry->hash = 0;
                entry->field_c = 0;
                entry->field_14 = 0;
                entry->field_18 = 0;
                entry->trackCount = 0;
                entry->tracks = nullptr;
                script = reinterpret_cast<Script*>(FEScript::Initialize(
                    reinterpret_cast<FEScript*>(fresh)));
                static_cast<volatile Script*>(script)->field_10 = 0;
                index = ~0u;
                offset = 0;
            }
            auto* const entry = static_cast<volatile Script*>(script);
            entry->hash = Word(chunk, 4);
            entry->field_c = Word(chunk, 8);
            entry->field_14 = Word(chunk, 0xc);
            FEScript::SetTrackCount(reinterpret_cast<FEScript*>(script),
                                    Word(chunk, 0x10));
            break;
        }
        case 0x6954: {
            if (script == nullptr) {
                break;
            }
            const unsigned id = Half(chunk, 4);
            track = reinterpret_cast<Track*>(FEScript::FindTrackByOutput(
                reinterpret_cast<FEScript*>(script), id));
            if (track != nullptr) {
                break;
            }
            auto* const entry = static_cast<volatile Script*>(script);
            const unsigned count = entry->trackCount + 1u;
            auto* const block = static_cast<unsigned*>(
                memory::runtime::Allocate(count * 0x38u + 4u));
            unsigned char* grown;
            if (block != nullptr) {
                grown = reinterpret_cast<unsigned char*>(block + 1);
                ConstructArray(block, grown, 0x38u, static_cast<int>(count),
                               reinterpret_cast<const void*>(FEKeyTrack::Initialize),
                               reinterpret_cast<const void*>(FEKeyTrack::Destroy));
            } else {
                grown = Opaque<unsigned char*>(nullptr);
            }
            using FindLibrary = void* NFS_THISCALL(void*, unsigned);
            using FindDefault = void* NFS_THISCALL(void*, unsigned);
            const unsigned kind = static_cast<volatile Object*>(
                fields->currentObject)->kind;
            void* const library = reinterpret_cast<void*>(
                reinterpret_cast<unsigned>(fields->engine) + 0x4130u);
            auto* placed = static_cast<TrackDefault*>(CodeAt<FindDefault>(0x005b0680u)(
                CodeAt<FindLibrary>(0x005b2c30u)(library, kind), id));
            unsigned char* const old = entry->tracks;
            unsigned char* cursor = old;
            unsigned copied = 0;
            unsigned char* element = grown;
            for (unsigned slot = 0; slot <= entry->trackCount; ++slot) {
                if (old != nullptr && copied < entry->trackCount &&
                    (placed == nullptr ||
                     static_cast<int>(reinterpret_cast<const volatile signed char*>(
                         cursor)[7]) <
                         static_cast<volatile TrackDefault*>(placed)->offset / 4)) {
                    FEKeyTrack::Assign(reinterpret_cast<FEKeyTrack*>(element),
                                       reinterpret_cast<const FEKeyTrack*>(cursor));
                    ++copied;
                    cursor = reinterpret_cast<unsigned char*>(
                        reinterpret_cast<unsigned>(cursor) + 0x38u);
                } else {
                    auto* const target = reinterpret_cast<volatile Track*>(element);
                    auto* const value = static_cast<volatile TrackDefault*>(placed);
                    target->kind = value->kind;
                    const unsigned char size = value->size;
                    const unsigned oldWord = target->packed;
                    target->size = size;
                    target->field_2 = 1;
                    target->field_3 = 0;
                    target->packed = oldWord ^
                        ((entry->field_c ^ oldWord) & 0x00ffffffu);
                    reinterpret_cast<volatile unsigned char*>(element)[7] =
                        static_cast<unsigned char>(
                            static_cast<unsigned>(value->offset) >> 2);
                    track = reinterpret_cast<Track*>(element);
                    placed = nullptr;
                }
                element = reinterpret_cast<unsigned char*>(
                    reinterpret_cast<unsigned>(element) + 0x38u);
            }
            if (old != nullptr) {
                using DestroyArray = void NFS_STDCALL(void*, unsigned, int, void*);
                ::nfs::array::DestroyElements(old, 0x38u,
                    *reinterpret_cast<const volatile int*>(old - 4),
                    reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(reinterpret_cast<void*>(FEKeyTrack::Destroy)));
                ::nfs::memory::runtime::Release(old - 4);
            }
            const unsigned grownCount = entry->trackCount + 1u;
            entry->tracks = grown;
            entry->trackCount = grownCount;
            break;
        }
        case 0x6e53: {
            auto* const fresh = static_cast<Script*>(CodeAt<Pool>(0x005c1c40u)(
                reinterpret_cast<void*>(NFS_AT(bss_0091DD0C))));
            auto* const entry = static_cast<volatile Script*>(fresh);
            StoreWord(fresh, 4, 0xabadcafeu);
            StoreWord(fresh, 8, 0xabadcafeu);
            entry->table = NFS_AT(rdata_008A2CA4, 0x48);
            entry->eventCount = 0;
            entry->events = nullptr;
            entry->field_2c = 0;
            entry->hash = 0;
            entry->field_c = 0;
            entry->field_14 = 0;
            entry->field_18 = 0;
            entry->trackCount = 0;
            entry->tracks = nullptr;
            entry->field_10 = 0;
            script = fresh;
            if (fields->readScriptNames != 0) {
                FEScript::SetName(reinterpret_cast<FEScript*>(script),
                                  reinterpret_cast<const char*>(chunk + 4));
            }
            index = ~0u;
            offset = 0;
            break;
        }
        case 0x6f54:
            reinterpret_cast<volatile unsigned char*>(track)[7] = chunk[4];
            break;
        case 0x7454:
            if (script != nullptr) {
                static_cast<volatile Track*>(track)->field_2 = chunk[4];
            }
            break;
        default:
            break;
        }
        chunk = reinterpret_cast<unsigned char*>(
            reinterpret_cast<unsigned>(chunk) + Half(chunk, 2) + 4u);
    }
    if (fields->inherited == 0) {
        auto* const list = reinterpret_cast<volatile ScriptList*>(
            reinterpret_cast<unsigned>(fields->currentObject) + 0x44u);
        if (script != nullptr) {
            AppendScript(list, script);
        }
    }
    auto* const last = static_cast<volatile Script*>(Opaque(script));
    if (last->hash == 0x001744b3u) {
        static_cast<volatile Object*>(fields->currentObject)->defaultScript = script;
    }
    return true;
}

}  // namespace nfs::frontend
