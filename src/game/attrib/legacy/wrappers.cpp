#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
}  // namespace nfs::attrib



// Тонкие обёртки над уже восстановленным слоем атрибутов: каждая знает свой
// ключ, своё смещение или свой размер по умолчанию и больше ничего.
//
// Все они зовут наш собственный код напрямую, а не через OriginalAt: по этим
// адресам уже стоят наши переходы, и обращение по адресу вернулось бы к нам
// же, а не в оригинал.

namespace nfs::attrib {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace

// Установка коллекции в дескриптор по паре ключей: ключ класса —
// константа в самой функции, ключ коллекции приходит аргументом.
// Двенадцать берут коллекцию строго, шесть — с откатом на
// коллекцию по умолчанию.
// 0x004707B0
void NFS_THISCALL Attrib_Gen_ecar_ChangeWithDefault(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollectionOrDefault(0xa5b543b7u, collection_key));
}
// 0x00470860
void NFS_THISCALL SetCollection_470860(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0x93c171e4u, collection_key));
}
// 0x004B89A0
void NFS_THISCALL Attrib_Gen_engineaudio_ChangeWithDefault(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollectionOrDefault(0x50eab0e6u, collection_key));
}
// 0x004E4FA0
void NFS_THISCALL SetCollection_4e4fa0(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollectionOrDefault(0x55624a85u, collection_key));
}
// 0x006709B0
void NFS_THISCALL SetCollection_6709b0(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0x7c90bb38u, collection_key));
}
// 0x006962F0
void NFS_THISCALL SetCollection_6962f0(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0x4a97ec8fu, collection_key));
}
// 0x006963A0
void NFS_THISCALL SetCollection_6963a0(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0x5d898ee7u, collection_key));
}
// 0x00696450
void NFS_THISCALL SetCollection_696450(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0xc1f0b434u, collection_key));
}
// 0x00696500
void NFS_THISCALL SetCollection_696500(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0xbd38d1cau, collection_key));
}
// 0x006965B0
void NFS_THISCALL SetCollection_6965b0(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0xafa210f0u, collection_key));
}
// 0x00696660
void NFS_THISCALL SetCollection_696660(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0x36350867u, collection_key));
}
// 0x00696710
void NFS_THISCALL SetCollection_696710(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0xf1f5fbc7u, collection_key));
}
// 0x006967C0
void NFS_THISCALL SetCollection_6967c0(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0x07a7a3e5u, collection_key));
}
// 0x00696870
void NFS_THISCALL SetCollection_696870(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0xc92a0142u, collection_key));
}
// 0x00696920
void NFS_THISCALL SetCollection_696920(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollection(0xb1669f64u, collection_key));
}
// 0x00703FD0
void NFS_THISCALL SetCollection_703fd0(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollectionOrDefault(0x4a97ec8fu, collection_key));
}
// 0x00704000
void NFS_THISCALL SetCollection_704000(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollectionOrDefault(0xbc683501u, collection_key));
}
// 0x00704030
void NFS_THISCALL Attrib_Gen_pursuitlevels_ChangeWithDefault(void* self, unsigned collection_key) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        attrib::FindCollectionOrDefault(0x551e22b3u, collection_key));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

// Элемент массива атрибутов по индексу с проверкой длины: массив
// лежит внутри объекта, на который смотрит поле +0x08, а элементы
// начинаются восемью байтами дальше заголовка. Сравнение
// беззнаковое, поэтому отрицательный индекс тоже отсекается.
// 0x00467E90
void* NFS_THISCALL ArrayAt_467e90(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x50));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x58 + index * 4;
}
// 0x00467ED0
void* NFS_THISCALL ArrayAt_467ed0(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x30));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x38 + index * 4;
}
// 0x00467F00
void* NFS_THISCALL ArrayAt_467f00(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x40));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x48 + index * 4;
}
// 0x00467F30
void* NFS_THISCALL ArrayAt_467f30(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x20));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x28 + index * 4;
}
// 0x00467F60
void* NFS_THISCALL ArrayAt_467f60(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x10));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x18 + index * 4;
}
// 0x00668CA0
void* NFS_THISCALL ArrayAt_668ca0(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x2c));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x34 + index * 4;
}
// 0x00668D20
void* NFS_THISCALL ArrayAt_668d20(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x40));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x48 + index * 4;
}
// 0x0068B020
void* NFS_THISCALL ArrayAt_68b020(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x3c));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x44 + index * 4;
}
// 0x0068B090
void* NFS_THISCALL ArrayAt_68b090(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x2c));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x34 + index * 4;
}
// 0x0068B340
void* NFS_THISCALL ArrayAt_68b340(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0xe0));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0xe8 + index * 4;
}
// 0x0068B3E0
void* NFS_THISCALL ArrayAt_68b3e0(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0xc0));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0xc8 + index * 4;
}
// 0x0068B440
void* NFS_THISCALL ArrayAt_68b440(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0xd0));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0xd8 + index * 4;
}
// 0x006FE8C0
void* NFS_THISCALL ArrayAt_6fe8c0(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x10));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x18 + index * 4;
}
// 0x00732B90
void* NFS_THISCALL ArrayAt_732b90(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0x90));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0x98 + index * 4;
}
// 0x00732BC0
void* NFS_THISCALL ArrayAt_732bc0(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0xc4));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0xcc + index * 4;
}
// 0x00732C70
void* NFS_THISCALL ArrayAt_732c70(void* self, unsigned index) {
    unsigned char* const owner = At<unsigned char*>(self, 0x8);
    const unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(owner + 0xd4));
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    return owner + 0xdc + index * 4;
}

// Значение курсора по индексу. Поле +0x0C — единственное значение,
// уложенное прямо в курсор: если оно есть, любой индекс кроме
// нулевого даёт значение по умолчанию. Если его нет, работа
// уходит в общий разбор курсора.
// 0x005E1A30
void* NFS_THISCALL CursorAt_5e1a30(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(4);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(4);
    }
    return single;
}
// 0x005E1C90
void* NFS_THISCALL CursorAt_5e1c90(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(4);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(4);
    }
    return single;
}
// 0x00609980
void* NFS_THISCALL CursorAt_609980(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(4);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(4);
    }
    return single;
}
// 0x006099B0
void* NFS_THISCALL CursorAt_6099b0(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(8);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(8);
    }
    return single;
}
// 0x006099E0
void* NFS_THISCALL CursorAt_6099e0(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(8);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(8);
    }
    return single;
}
// 0x00609A10
void* NFS_THISCALL CursorAt_609a10(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(4);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(4);
    }
    return single;
}
// 0x00609A40
void* NFS_THISCALL CursorAt_609a40(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(2);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(2);
    }
    return single;
}
// 0x00609A70
void* NFS_THISCALL CursorAt_609a70(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(1);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(1);
    }
    return single;
}
// 0x00609AA0
void* NFS_THISCALL CursorAt_609aa0(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(8);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(8);
    }
    return single;
}
// 0x00609AD0
void* NFS_THISCALL CursorAt_609ad0(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(4);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(4);
    }
    return single;
}
// 0x00609B00
void* NFS_THISCALL CursorAt_609b00(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(2);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(2);
    }
    return single;
}
// 0x00609B30
void* NFS_THISCALL CursorAt_609b30(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(1);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(1);
    }
    return single;
}
// 0x00609B60
void* NFS_THISCALL CursorAt_609b60(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(1);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(1);
    }
    return single;
}
// 0x00609B90
void* NFS_THISCALL CursorAt_609b90(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(16);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(16);
    }
    return single;
}
// 0x00609BC0
void* NFS_THISCALL CursorAt_609bc0(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(4);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(4);
    }
    return single;
}
// 0x00609BF0
void* NFS_THISCALL CursorAt_609bf0(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(1);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(1);
    }
    return single;
}
// 0x0066F030
void* NFS_THISCALL CursorAt_66f030(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(12);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(12);
    }
    return single;
}
// 0x00695750
void* NFS_THISCALL CursorAt_695750(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(1);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(1);
    }
    return single;
}
// 0x006957E0
void* NFS_THISCALL CursorAt_6957e0(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(32);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(32);
    }
    return single;
}
// 0x0076BB40
void* NFS_THISCALL CursorAt_76bb40(void* self, int index) {
    void* const single = At<void*>(self, 0xc);
    if (single == nullptr) {
        void* const value = attrib::CursorGetValuePtr(
            static_cast<attrib::EntryCursor*>(self), index);
        if (value != nullptr) {
            return value;
        }
        return attrib::DefaultValuePtr(16);
    }
    if (index != 0) {
        return attrib::DefaultValuePtr(16);
    }
    return single;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004707b0, nfs::attrib::Attrib_Gen_ecar_ChangeWithDefault);
NFS_DIAGNOSTIC_CODE(0x004707b0, nfs::attrib::Attrib_Gen_ecar_ChangeWithDefault);
NFS_BIND_CODE(0x00470860, nfs::attrib::SetCollection_470860);
NFS_DIAGNOSTIC_CODE(0x00470860, nfs::attrib::SetCollection_470860);
NFS_BIND_CODE(0x004b89a0, nfs::attrib::Attrib_Gen_engineaudio_ChangeWithDefault);
NFS_DIAGNOSTIC_CODE(0x004b89a0, nfs::attrib::Attrib_Gen_engineaudio_ChangeWithDefault);
NFS_BIND_CODE(0x004e4fa0, nfs::attrib::SetCollection_4e4fa0);
NFS_DIAGNOSTIC_CODE(0x004e4fa0, nfs::attrib::SetCollection_4e4fa0);
NFS_BIND_CODE(0x006709b0, nfs::attrib::SetCollection_6709b0);
NFS_DIAGNOSTIC_CODE(0x006709b0, nfs::attrib::SetCollection_6709b0);
NFS_BIND_CODE(0x006962f0, nfs::attrib::SetCollection_6962f0);
NFS_DIAGNOSTIC_CODE(0x006962f0, nfs::attrib::SetCollection_6962f0);
NFS_BIND_CODE(0x006963a0, nfs::attrib::SetCollection_6963a0);
NFS_DIAGNOSTIC_CODE(0x006963a0, nfs::attrib::SetCollection_6963a0);
NFS_BIND_CODE(0x00696450, nfs::attrib::SetCollection_696450);
NFS_DIAGNOSTIC_CODE(0x00696450, nfs::attrib::SetCollection_696450);
NFS_BIND_CODE(0x00696500, nfs::attrib::SetCollection_696500);
NFS_DIAGNOSTIC_CODE(0x00696500, nfs::attrib::SetCollection_696500);
NFS_BIND_CODE(0x006965b0, nfs::attrib::SetCollection_6965b0);
NFS_DIAGNOSTIC_CODE(0x006965b0, nfs::attrib::SetCollection_6965b0);
NFS_BIND_CODE(0x00696660, nfs::attrib::SetCollection_696660);
NFS_DIAGNOSTIC_CODE(0x00696660, nfs::attrib::SetCollection_696660);
NFS_BIND_CODE(0x00696710, nfs::attrib::SetCollection_696710);
NFS_DIAGNOSTIC_CODE(0x00696710, nfs::attrib::SetCollection_696710);
NFS_BIND_CODE(0x006967c0, nfs::attrib::SetCollection_6967c0);
NFS_DIAGNOSTIC_CODE(0x006967c0, nfs::attrib::SetCollection_6967c0);
NFS_BIND_CODE(0x00696870, nfs::attrib::SetCollection_696870);
NFS_DIAGNOSTIC_CODE(0x00696870, nfs::attrib::SetCollection_696870);
NFS_BIND_CODE(0x00696920, nfs::attrib::SetCollection_696920);
NFS_DIAGNOSTIC_CODE(0x00696920, nfs::attrib::SetCollection_696920);
NFS_BIND_CODE(0x00703fd0, nfs::attrib::SetCollection_703fd0);
NFS_DIAGNOSTIC_CODE(0x00703fd0, nfs::attrib::SetCollection_703fd0);
NFS_BIND_CODE(0x00704000, nfs::attrib::SetCollection_704000);
NFS_DIAGNOSTIC_CODE(0x00704000, nfs::attrib::SetCollection_704000);
NFS_BIND_CODE(0x00704030, nfs::attrib::Attrib_Gen_pursuitlevels_ChangeWithDefault);
NFS_DIAGNOSTIC_CODE(0x00704030, nfs::attrib::Attrib_Gen_pursuitlevels_ChangeWithDefault);
NFS_BIND_CODE(0x00467e90, nfs::attrib::ArrayAt_467e90);
NFS_DIAGNOSTIC_CODE(0x00467e90, nfs::attrib::ArrayAt_467e90);
NFS_BIND_CODE(0x00467ed0, nfs::attrib::ArrayAt_467ed0);
NFS_DIAGNOSTIC_CODE(0x00467ed0, nfs::attrib::ArrayAt_467ed0);
NFS_BIND_CODE(0x00467f00, nfs::attrib::ArrayAt_467f00);
NFS_DIAGNOSTIC_CODE(0x00467f00, nfs::attrib::ArrayAt_467f00);
NFS_BIND_CODE(0x00467f30, nfs::attrib::ArrayAt_467f30);
NFS_DIAGNOSTIC_CODE(0x00467f30, nfs::attrib::ArrayAt_467f30);
NFS_BIND_CODE(0x00467f60, nfs::attrib::ArrayAt_467f60);
NFS_DIAGNOSTIC_CODE(0x00467f60, nfs::attrib::ArrayAt_467f60);
NFS_BIND_CODE(0x00668ca0, nfs::attrib::ArrayAt_668ca0);
NFS_DIAGNOSTIC_CODE(0x00668ca0, nfs::attrib::ArrayAt_668ca0);
NFS_BIND_CODE(0x00668d20, nfs::attrib::ArrayAt_668d20);
NFS_DIAGNOSTIC_CODE(0x00668d20, nfs::attrib::ArrayAt_668d20);
NFS_BIND_CODE(0x0068b020, nfs::attrib::ArrayAt_68b020);
NFS_DIAGNOSTIC_CODE(0x0068b020, nfs::attrib::ArrayAt_68b020);
NFS_BIND_CODE(0x0068b090, nfs::attrib::ArrayAt_68b090);
NFS_DIAGNOSTIC_CODE(0x0068b090, nfs::attrib::ArrayAt_68b090);
NFS_BIND_CODE(0x0068b340, nfs::attrib::ArrayAt_68b340);
NFS_DIAGNOSTIC_CODE(0x0068b340, nfs::attrib::ArrayAt_68b340);
NFS_BIND_CODE(0x0068b3e0, nfs::attrib::ArrayAt_68b3e0);
NFS_DIAGNOSTIC_CODE(0x0068b3e0, nfs::attrib::ArrayAt_68b3e0);
NFS_BIND_CODE(0x0068b440, nfs::attrib::ArrayAt_68b440);
NFS_DIAGNOSTIC_CODE(0x0068b440, nfs::attrib::ArrayAt_68b440);
NFS_BIND_CODE(0x006fe8c0, nfs::attrib::ArrayAt_6fe8c0);
NFS_DIAGNOSTIC_CODE(0x006fe8c0, nfs::attrib::ArrayAt_6fe8c0);
NFS_BIND_CODE(0x00732b90, nfs::attrib::ArrayAt_732b90);
NFS_DIAGNOSTIC_CODE(0x00732b90, nfs::attrib::ArrayAt_732b90);
NFS_BIND_CODE(0x00732bc0, nfs::attrib::ArrayAt_732bc0);
NFS_DIAGNOSTIC_CODE(0x00732bc0, nfs::attrib::ArrayAt_732bc0);
NFS_BIND_CODE(0x00732c70, nfs::attrib::ArrayAt_732c70);
NFS_DIAGNOSTIC_CODE(0x00732c70, nfs::attrib::ArrayAt_732c70);
NFS_BIND_CODE(0x005e1a30, nfs::attrib::CursorAt_5e1a30);
NFS_DIAGNOSTIC_CODE(0x005e1a30, nfs::attrib::CursorAt_5e1a30);
NFS_BIND_CODE(0x005e1c90, nfs::attrib::CursorAt_5e1c90);
NFS_DIAGNOSTIC_CODE(0x005e1c90, nfs::attrib::CursorAt_5e1c90);
NFS_BIND_CODE(0x00609980, nfs::attrib::CursorAt_609980);
NFS_DIAGNOSTIC_CODE(0x00609980, nfs::attrib::CursorAt_609980);
NFS_BIND_CODE(0x006099b0, nfs::attrib::CursorAt_6099b0);
NFS_DIAGNOSTIC_CODE(0x006099b0, nfs::attrib::CursorAt_6099b0);
NFS_BIND_CODE(0x006099e0, nfs::attrib::CursorAt_6099e0);
NFS_DIAGNOSTIC_CODE(0x006099e0, nfs::attrib::CursorAt_6099e0);
NFS_BIND_CODE(0x00609a10, nfs::attrib::CursorAt_609a10);
NFS_DIAGNOSTIC_CODE(0x00609a10, nfs::attrib::CursorAt_609a10);
NFS_BIND_CODE(0x00609a40, nfs::attrib::CursorAt_609a40);
NFS_DIAGNOSTIC_CODE(0x00609a40, nfs::attrib::CursorAt_609a40);
NFS_BIND_CODE(0x00609a70, nfs::attrib::CursorAt_609a70);
NFS_DIAGNOSTIC_CODE(0x00609a70, nfs::attrib::CursorAt_609a70);
NFS_BIND_CODE(0x00609aa0, nfs::attrib::CursorAt_609aa0);
NFS_DIAGNOSTIC_CODE(0x00609aa0, nfs::attrib::CursorAt_609aa0);
NFS_BIND_CODE(0x00609ad0, nfs::attrib::CursorAt_609ad0);
NFS_DIAGNOSTIC_CODE(0x00609ad0, nfs::attrib::CursorAt_609ad0);
NFS_BIND_CODE(0x00609b00, nfs::attrib::CursorAt_609b00);
NFS_DIAGNOSTIC_CODE(0x00609b00, nfs::attrib::CursorAt_609b00);
NFS_BIND_CODE(0x00609b30, nfs::attrib::CursorAt_609b30);
NFS_DIAGNOSTIC_CODE(0x00609b30, nfs::attrib::CursorAt_609b30);
NFS_BIND_CODE(0x00609b60, nfs::attrib::CursorAt_609b60);
NFS_DIAGNOSTIC_CODE(0x00609b60, nfs::attrib::CursorAt_609b60);
NFS_BIND_CODE(0x00609b90, nfs::attrib::CursorAt_609b90);
NFS_DIAGNOSTIC_CODE(0x00609b90, nfs::attrib::CursorAt_609b90);
NFS_BIND_CODE(0x00609bc0, nfs::attrib::CursorAt_609bc0);
NFS_DIAGNOSTIC_CODE(0x00609bc0, nfs::attrib::CursorAt_609bc0);
NFS_BIND_CODE(0x00609bf0, nfs::attrib::CursorAt_609bf0);
NFS_DIAGNOSTIC_CODE(0x00609bf0, nfs::attrib::CursorAt_609bf0);
NFS_BIND_CODE(0x0066f030, nfs::attrib::CursorAt_66f030);
NFS_DIAGNOSTIC_CODE(0x0066f030, nfs::attrib::CursorAt_66f030);
NFS_BIND_CODE(0x00695750, nfs::attrib::CursorAt_695750);
NFS_DIAGNOSTIC_CODE(0x00695750, nfs::attrib::CursorAt_695750);
NFS_BIND_CODE(0x006957e0, nfs::attrib::CursorAt_6957e0);
NFS_DIAGNOSTIC_CODE(0x006957e0, nfs::attrib::CursorAt_6957e0);
NFS_BIND_CODE(0x0076bb40, nfs::attrib::CursorAt_76bb40);
NFS_DIAGNOSTIC_CODE(0x0076bb40, nfs::attrib::CursorAt_76bb40);
