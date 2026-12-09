#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/widgets/fe_group.h"
#include "game/frontend/scripts/fescript.h"
#include "game/frontend/widgets/fe_list.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/package_reader.h"
#include "game/frontend/packages/fepackage.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL Lookup_5b8f20(void* self, unsigned key, void** value, void** owner);
void NFS_THISCALL ApplyGridMessage(void* self, void* message);
void NFS_THISCALL Dispatch_5bf060(void* self, const void* message);
void NFS_THISCALL VisitWindow_5add30(void* self);
void NFS_THISCALL SetCount_5bb370(void* self, unsigned count);
void NFS_THISCALL SetText_5b6df0(void* self, const char* text);

namespace {
using namespace package_reading;
using Free = void(void*);
using Delete = void NFS_THISCALL(void*, int);
using Clone = void* NFS_THISCALL(void*, int);

template <class Function>
Function* Slot(void* object, unsigned index) {
    return reinterpret_cast<Function*>((*static_cast<void***>(object))[index]);
}
unsigned Word(const void* pointer, unsigned byteOffset) {
    return *reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<unsigned>(pointer) + byteOffset);
}
unsigned Half(const void* pointer, unsigned byteOffset) {
    return *reinterpret_cast<const volatile unsigned short*>(
        reinterpret_cast<unsigned>(pointer) + byteOffset);
}
unsigned char* NextChunk(unsigned char* chunk) {
    return reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(chunk) + 8u + Word(chunk, 4));
}

struct CopyConstruction {
    void* block;
    const void* source;
    volatile bool armed;
};
void ConstructCopy(void* payload) {
    auto& scope = *static_cast<CopyConstruction*>(payload);
    static_cast<FEObject*>(scope.block)->CopyInitialize(scope.source, 1);
    auto* const copy = static_cast<volatile Object*>(scope.block);
    copy->table = NFS_AT(rdata_008A2DEC, 0x38);
    copy->field_5c = NFS_AT(rdata_008A2C14, 4);
    copy->field_64 = 0;
    copy->field_68 = 0;
    copy->field_60 = 0;
    scope.armed = false;
}
void ReleaseFailedCopy(void* payload) {
    auto& scope = *static_cast<CopyConstruction*>(payload);
    if (scope.armed) {
        scope.armed = false;
        CodeAt<Free>(0x00652b00u)(scope.block);
    }
}

unsigned FamilyOfKind(unsigned kind) {
    static const unsigned char families[12] = {0, 1, 5, 2, 5, 3, 5, 5, 0, 0, 5, 4};
    return families[kind - 1u];
}
}  // namespace

bool PackageReader::ReadObjects(const void* payload, unsigned length) {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    auto* cursor = static_cast<unsigned char*>(const_cast<void*>(payload));
    auto* const end = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(cursor) + length);
    fields->inherited = 0;
    while (cursor < end) {
        const unsigned tag = Half(cursor, 0);
        switch (tag) {
        case 0x504fu: {
            auto* record = static_cast<volatile Object*>(fields->currentObject);
            record->id = Word(cursor, 4);
            record->field_10 = Word(cursor, 8);
            record->flags = Word(cursor, 0xc);
            record->field_22 = static_cast<unsigned short>(Word(cursor, 0x10));
            if ((record->flags & 0x100000u) != 0) {
                if (!Lookup_5b8f20(this, record->id,
                                   &declaration, &field_20)) {
                    void* const held = fields->currentObject;
                    if (held != nullptr) {
                        Slot<Delete>(held, 0)(held, 1);
                    }
                    fields->currentObject = nullptr;
                    return false;
                }
                auto* const declared = static_cast<volatile Object*>(
                    fields->declaration);
                fields->inherited = 1;
                record = static_cast<volatile Object*>(fields->currentObject);
                record->flags = record->flags | declared->flags;
                if (record->field_22 == 0xffffu) {
                    record->field_24 = declared->field_24;
                    record->field_28 = declared->field_28;
                }
                void* copy = nullptr;
                if (declared->kind != 5u) {
                    void* const source = const_cast<Object*>(declared);
                    copy = Slot<Clone>(source, 1)(source, 1);
                } else {
                    copy = memory::runtime::Allocate(0x6cu);
                    if (copy != nullptr) {
                        CopyConstruction scope{
                            copy, const_cast<Object*>(declared), true};
                        platform::RunWithRuntimeCleanup(
                            ConstructCopy, ReleaseFailedCopy, &scope);
                    }
                }
                record = static_cast<volatile Object*>(fields->currentObject);
                auto* const copied = static_cast<volatile Object*>(copy);
                copied->id = record->id;
                copied->field_10 = record->field_10;
                copied->flags = record->flags;
                copied->field_22 = record->field_22;
                copied->field_24 = record->field_24;
                copied->field_28 = record->field_28;
                void* const replaced = fields->currentObject;
                if (replaced != nullptr) {
                    Slot<Delete>(replaced, 0)(replaced, 1);
                }
                fields->currentObject = copy;
                auto* child = static_cast<Script*>(copied->scripts);
                while (child != nullptr) {
                    auto* const entry = static_cast<volatile Script*>(child);
                    const unsigned wanted = entry->field_18;
                    if (wanted != 0) {
                        auto* const target = reinterpret_cast<volatile Script*>(wanted);
                        entry->field_18 = target->hash;
                    }
                    child = entry->next;
                }
            }
            auto* const built = static_cast<volatile Object*>(fields->currentObject);
            if ((built->flags & 0x10000000u) != 0) {
                auto* const owner = static_cast<volatile Contents*>(fields->package);
                void** const buttons = owner->buttons;
                buttons[fields->buttonIndex] = const_cast<Object*>(built);
                fields->buttonIndex = fields->buttonIndex + 1u;
            }
            break;
        }
        case 0x4153u: {
            const unsigned count = Half(cursor, 2) >> 2;
            const volatile unsigned* const source =
                reinterpret_cast<const volatile unsigned*>(cursor + 4);
            for (unsigned index = 0; index < count; ++index) {
                volatile unsigned* const slots = static_cast<volatile Object*>(
                    fields->currentObject)->slots;
                slots[index] = source[index];
            }
            break;
        }
        case 0x4150u: {
            auto* const held = static_cast<volatile Object*>(fields->cachedParent);
            if (held == nullptr || held->id != Word(cursor, 4)) {
                fields->cachedParent = FEPackage::FindObjectByGuid(
                    static_cast<FEPackage*>(fields->package), Word(cursor, 4));
            }
            fields->targetParent = fields->cachedParent;
            break;
        }
        case 0x684fu:
            static_cast<volatile Object*>(fields->currentObject)->field_10 =
                Word(cursor, 4);
            break;
        case 0x744fu:
            fields->currentObject = CreateObject(this, Word(cursor, 4));
            break;
        case 0x6e4fu:
            if (fields->readObjectNames != 0) {
                using SetName = void NFS_THISCALL(void*, const char*);
                CodeAt<SetName>(0x005b12f0u)(fields->currentObject,
                    reinterpret_cast<const char*>(cursor + 4));
            }
            break;
        default: {
            auto* const record = static_cast<volatile Object*>(fields->currentObject);
            if (record == nullptr) {
                break;
            }
            const unsigned kind = record->kind;
            if (kind - 1u > 0xbu) {
                break;
            }
            switch (FamilyOfKind(kind)) {
            case 0:
                if (tag == 0x6649u) {
                    record->field_5c = Word(cursor, 4);
                }
                break;
            case 1:
                Dispatch_5bf060(this, cursor);
                break;
            case 2:
                ApplyLayoutRecord(this, reinterpret_cast<const RecordChunk*>(cursor));
                break;
            case 3:
                ApplyGridMessage(this, cursor);
                break;
            case 4:
                ApplyInstanceFlags(this, reinterpret_cast<RecordChunk*>(cursor));
                ApplyMessageFields(this, reinterpret_cast<RecordChunk*>(cursor));
                break;
            default:
                break;
            }
            break;
        }
        }
        cursor = reinterpret_cast<unsigned char*>(
            reinterpret_cast<unsigned>(cursor) + Half(cursor, 2) + 4u);
    }
    return true;
}

void PackageReader::ReadButtons(unsigned char* chunk) {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    auto* const owner = static_cast<volatile Contents*>(fields->package);
    const unsigned count = Word(chunk, 8);
    fields->buttonCount = count;
    ::nfs::memory::runtime::Release(owner->buttons);
    owner->buttons = nullptr;
    if (count != 0) {
        owner->buttons = static_cast<void**>(
            memory::runtime::Allocate(count * 4u));
    }
    owner->buttonCount = count;
}

bool PackageReader::ReadObjectBody(unsigned char* body) {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const end = NextChunk(body);
    unsigned char* part = body + 8;
    fields->currentObject = nullptr;
    fields->targetParent = nullptr;
    if (part >= end) {
        return true;
    }
    do {
        const unsigned tag = Word(part, 0);
        if (tag == 0x446a624fu) {
            if (!ReadObjects(part + 8, Word(part, 4))) {
                return false;
            }
        } else if (tag == 0x5267734du) {
            ReadMessages(part + 8, Word(part, 4), 0);
        } else if (tag == 0x70726353u) {
            ReadScripts(part + 8, Word(part, 4));
        }
        part = NextChunk(part);
    } while (part < end);
    auto* const built = static_cast<volatile Object*>(fields->currentObject);
    if (built == nullptr) {
        return true;
    }
    const unsigned kind = built->kind;
    if (kind == 4u) {
        reinterpret_cast<FEList*>(const_cast<Object*>(built))->RebuildAxes();
    } else if (kind == 6u) {
        VisitWindow_5add30(const_cast<Object*>(built));
    }
    auto* node = static_cast<Script*>(
        static_cast<volatile Object*>(fields->currentObject)->scripts);
    while (node != nullptr) {
        auto* const entry = static_cast<volatile Script*>(node);
        const unsigned wanted = entry->field_18;
        if (wanted != 0) {
            auto* scan = static_cast<Script*>(
                static_cast<volatile Object*>(fields->currentObject)->scripts);
            while (scan != nullptr &&
                   static_cast<volatile Script*>(scan)->hash != wanted) {
                scan = static_cast<volatile Script*>(scan)->next;
            }
            StoreWord(node, 0x18, scan);
        }
        node = entry->next;
    }
    auto* const owner = static_cast<volatile Object*>(fields->currentObject);
    auto* found = static_cast<Script*>(owner->scripts);
    while (found != nullptr &&
           static_cast<volatile Script*>(found)->hash != 0x001744b3u) {
        found = static_cast<volatile Script*>(found)->next;
    }
    owner->defaultScript = found;
    if (found != nullptr) {
        reinterpret_cast<FEObject*>(const_cast<Object*>(owner))
            ->ApplyCurrentTrackOffsets();
    }
    auto* const selected = static_cast<volatile Script*>(Opaque(found));
    selected->field_10 = 0;
    if (fields->libraryPackage == 0) {
        unsigned char index = 0;
        if (selected->trackCount != 0) {
            do {
                FEScript::SampleTrackToObject(
                    reinterpret_cast<FEScript*>(found), index, 0,
                    reinterpret_cast<FEObject*>(fields->currentObject));
                ++index;
            } while (index < selected->trackCount);
        }
    }
    FEGroup* const parent = static_cast<FEGroup*>(fields->targetParent);
    if (parent != nullptr) {
        parent->AppendChild(
            static_cast<FEObject*>(fields->currentObject));
    } else {
        FEPackage::AdoptObject(static_cast<FEPackage*>(fields->package),
                               static_cast<FEObject*>(fields->currentObject));
    }
    return true;
}

bool PackageReader::ReadObjectContainers() {
    unsigned char* const stream = static_cast<volatile PackageReader*>(this)->image;
    unsigned char* const streamEnd = NextChunk(stream);
    unsigned char* cursor = stream + 8;
    while (Word(cursor, 0) != 0xcc6a624fu) {
        if (cursor == streamEnd) {
            if (Word(cursor, 0) != 0xcc6a624fu) {
                return false;
            }
            break;
        }
        cursor = NextChunk(cursor);
    }
    unsigned char* const containerEnd = NextChunk(cursor);
    unsigned char* chunk = cursor + 8;
    if (chunk == nullptr || containerEnd == nullptr) {
        return false;
    }
    unsigned tag = Word(chunk, 0);
    while (tag != 0xea624f46u) {
        if (chunk >= containerEnd) {
            return true;
        }
        if (tag == 0x6e747542u) {
            ReadButtons(chunk);
        }
        chunk = NextChunk(chunk);
        tag = Word(chunk, 0);
    }
    if (chunk >= containerEnd) {
        return true;
    }
    do {
        if (!ReadObjectBody(chunk)) {
            return false;
        }
        chunk = NextChunk(chunk);
    } while (chunk < containerEnd);
    return true;
}

unsigned char PackageReader::ReadMessages(unsigned char* chunks, unsigned length,
                                          unsigned char separate) {
    auto* const fields = static_cast<volatile PackageReader*>(this);
    unsigned char* const end = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(chunks) + length);
    MessageRecord* record = nullptr;
    Message* node = nullptr;
    unsigned index = ~0u;
    for (unsigned char* chunk = chunks; chunk < end;
         chunk = reinterpret_cast<unsigned char*>(
             reinterpret_cast<unsigned>(chunk) + Half(chunk, 2) + 4u)) {
        switch (Half(chunk, 0)) {
        case 0x6952u: {
            ++index;
            auto* const records = static_cast<volatile Message*>(node)->records;
            record = reinterpret_cast<MessageRecord*>(
                reinterpret_cast<unsigned>(records) + index * 12u);
            static_cast<volatile MessageRecord*>(record)->key = Word(chunk, 4);
            break;
        }
        case 0x694du: {
            const unsigned value = Word(chunk, 4);
            void* existing = nullptr;
            if (separate == 0 && fields->inherited != 0) {
                using Find = void* NFS_THISCALL(void*, void*);
                existing = CodeAt<Find>(0x005b1380u)(
                    fields->currentObject, reinterpret_cast<void*>(value));
            }
            if (existing != nullptr) {
                node = static_cast<Message*>(existing);
                unsigned char* const array = static_cast<volatile Message*>(node)->records;
                if (array != nullptr) {
                    unsigned char* const raw = array - 4;
                    using DestroyArray = void NFS_STDCALL(void*, unsigned, int, void*);
                    ::nfs::array::DestroyElements(array, 0xc,
                        *reinterpret_cast<const volatile int*>(raw),
                        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005b6dc0u)));
                    ::nfs::memory::runtime::Release(raw);
                }
                static_cast<volatile Message*>(node)->records = nullptr;
                static_cast<volatile Message*>(node)->count = 0;
                index = ~0u;
                break;
            }
            using Acquire = void* NFS_THISCALL(void*);
            auto* const fresh = static_cast<Message*>(CodeAt<Acquire>(0x005c1d00u)(
                reinterpret_cast<void*>(NFS_AT(bss_0091DD3C))));
            auto* const message = static_cast<volatile Message*>(fresh);
            StoreWord(fresh, 4, 0xabadcafeu);
            StoreWord(fresh, 8, 0xabadcafeu);
            message->table = NFS_AT(rdata_008A2C14, 0x14);
            message->key = 0;
            message->count = 0;
            message->records = nullptr;
            node = fresh;
            message->key = value;
            if (separate != 0) {
                FEPackage::AppendSeparateMessage(
                    static_cast<FEPackage*>(fields->package), fresh);
            } else {
                using Append = void NFS_THISCALL(void*, void*);
                CodeAt<Append>(0x0050d700u)(reinterpret_cast<void*>(
                    reinterpret_cast<unsigned>(fields->currentObject) + 0x34u), fresh);
            }
            index = ~0u;
            break;
        }
        case 0x434du:
            SetCount_5bb370(node, Word(chunk, 4));
            break;
        case 0x7352u:
            SetText_5b6df0(record, reinterpret_cast<const char*>(chunk + 4));
            break;
        case 0x7452u:
            static_cast<volatile MessageRecord*>(record)->field_8 = Word(chunk, 4);
            break;
        case 0x7552u:
            static_cast<volatile MessageRecord*>(record)->field_4 = Word(chunk, 4);
            break;
        default:
            break;
        }
    }
    return 1;
}

}  // namespace nfs::frontend
