#include "game/memory/pools/fast_memory.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/attrib/images/material_tree.h"
#include "game/lua/bindings/binding_value_tree.h"
#include "game/attrib/database/database.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/stl/trees/statictreeheader.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
void NFS_THISCALL Erase_5f2530(void* tree, void* node);
void NFS_THISCALL Erase_5f9b50(void* tree, void* node);
}  // namespace nfs::race
namespace nfs::world {
void NFS_THISCALL Erase_6e2930(void* self, void* node);
}  // namespace nfs::world



// Красно-чёрное дерево MSVC 7.1 ещё раз: те же операции, что уже разобраны
// в шаблоне src/game/stl/trees/tree.h, но инстанцированные под другие типы
// значений. Шаблон сюда не подходит — у каждого инстанцирования свой размер
// значения, а значит своё смещение признака листа, — поэтому здесь они
// выписаны по дизассемблеру, а tree.h служил образцом для сверки: каждая
// функция ниже совпала с ним шаг в шаг, включая места, где оригинал
// перечитывает поле вместо того, чтобы держать его в регистре.
//
// Раскладка узла одна на всех: +0x00 левый, +0x04 родитель, +0x08 правый,
// +0x0C значение, дальше цвет и признак листа. Разъезжается только хвост,
// и все смещения признака листа взяты из самих инструкций, а не выведены
// из предполагаемого размера значения.
//
// Что сверялось особо: `jae` в нижней границе беззнаковый; шаг назад от
// begin() пишет итератор внутри цикла и оставляет его на корне — это не
// ошибка транскрипции, так в оригинале; узлы возвращаются в тот же пул
// мелких блоков gFastMem, из которого их выдал _Buynode, и с тем же
// размером, который стоит в инструкции push.
//
// Шесть членов последнего семейства сюда не попали: они зовут EraseRange
// двух кэшей атрибутов, и те уже наши — вызов через адрес вернулся бы в наш
// же код. Их место в attrib/cache.cpp, рядом с остальными обёртками этих
// двух деревьев.

namespace nfs::stl {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace

using EraseRangeFn = void* NFS_THISCALL(void*, void**, void*, void*);
using EraseNodeFn = void** NFS_THISCALL(void*, void**, void*);
using EraseSubtreeFn = void NFS_THISCALL(void*, void*);
using InsertAtFn = void** NFS_THISCALL(void*, void**, unsigned char, void*,
                                       const unsigned*);

// stl/treecopyvalue.cpp: _Insert для четырёх деревьев, у значения которых есть
// конструктор копирования. Подпись — та же InsertAtFn; вызов по имени, потому
// что эти три адреса теперь наши, и обращение к ним через OriginalAt вернуло бы
// управление обратно в наш же код.
struct Ins_5f79d0;
struct Ins_61f200;
struct Ins_6e3050;
template <class T>
void** NFS_THISCALL InsertAt(void* self, void** out, unsigned char add_left,
                             void* where, const unsigned* value);

// _Rrotate: левый ребёнок поднимается на место узла. Перевешивается
// он только если это настоящий узел — у стража свой родитель, и
// затереть его значило бы потерять корень.
// 0x005003E0
void NFS_THISCALL Rrotate_5003e0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00504790
void NFS_THISCALL Rrotate_504790(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0058B290
void NFS_THISCALL Rrotate_58b290(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = *reinterpret_cast<void**>(static_cast<unsigned char*>(self) +
        offsetof(::nfs::stl::StaticTreeHeader, field_04));
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0058B3F0
void NFS_THISCALL Rrotate_58b3f0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = *reinterpret_cast<void**>(static_cast<unsigned char*>(self) +
        offsetof(::nfs::stl::StaticTreeHeader, field_04));
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0058B550
void NFS_THISCALL Rrotate_58b550(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x11) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = *reinterpret_cast<void**>(static_cast<unsigned char*>(self) +
        offsetof(::nfs::stl::StaticTreeHeader, field_04));
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005DEBB0
void NFS_THISCALL Rrotate_5debb0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005DED90
void NFS_THISCALL Rrotate_5ded90(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E6890
void NFS_THISCALL Rrotate_5e6890(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x1d) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E6B30
void NFS_THISCALL Rrotate_5e6b30(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x21) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E6D60
void NFS_THISCALL Rrotate_5e6d60(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x21) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00608920
void NFS_THISCALL Rrotate_608920(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00609370
void NFS_THISCALL Rrotate_609370(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x19) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0060CBF0
void NFS_THISCALL Rrotate_60cbf0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x21) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006297C0
void NFS_THISCALL Rrotate_6297c0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006550F0
void NFS_THISCALL Rrotate_6550f0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x29) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0066D5B0
void NFS_THISCALL Rrotate_66d5b0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0066E410
void NFS_THISCALL Rrotate_66e410(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0066E4D0
void NFS_THISCALL Rrotate_66e4d0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00695180
void NFS_THISCALL Rrotate_695180(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006D9CF0
void NFS_THISCALL Rrotate_6d9cf0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x25) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006EB320
void NFS_THISCALL Rrotate_6eb320(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00726160
void NFS_THISCALL Rrotate_726160(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0073F730
void NFS_THISCALL Rrotate_73f730(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0076A020
void NFS_THISCALL Rrotate_76a020(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0076A5C0
void NFS_THISCALL Rrotate_76a5c0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0076A780
void NFS_THISCALL Rrotate_76a780(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0076AFB0
void NFS_THISCALL Rrotate_76afb0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0076B5A0
void NFS_THISCALL Rrotate_76b5a0(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00792790
void NFS_THISCALL Rrotate_792790(void* self, void* node) {
    void* const pivot = At<void*>(node, 0);
    At<void*>(node, 0) = At<void*>(pivot, 8);
    if (At<unsigned char>(At<void*>(pivot, 8), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 8), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 8)) {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    }

    At<void*>(pivot, 8) = node;
    At<void*>(node, 4) = pivot;
}

// _Lrotate, зеркало предыдущего.
// 0x00504730
void NFS_THISCALL Lrotate_504730(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00504890
void NFS_THISCALL Lrotate_504890(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0058B230
void NFS_THISCALL Lrotate_58b230(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = *reinterpret_cast<void**>(static_cast<unsigned char*>(self) +
        offsetof(::nfs::stl::StaticTreeHeader, field_04));
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0058B390
void NFS_THISCALL Lrotate_58b390(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = *reinterpret_cast<void**>(static_cast<unsigned char*>(self) +
        offsetof(::nfs::stl::StaticTreeHeader, field_04));
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0058B4F0
void NFS_THISCALL Lrotate_58b4f0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x11) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = *reinterpret_cast<void**>(static_cast<unsigned char*>(self) +
        offsetof(::nfs::stl::StaticTreeHeader, field_04));
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E5F20
void NFS_THISCALL Lrotate_5e5f20(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E6070
void NFS_THISCALL Lrotate_5e6070(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E6830
void NFS_THISCALL Lrotate_5e6830(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x1d) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E6AD0
void NFS_THISCALL Lrotate_5e6ad0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x21) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x005E6D00
void NFS_THISCALL Lrotate_5e6d00(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x21) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0060C680
void NFS_THISCALL Lrotate_60c680(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0060CB90
void NFS_THISCALL Lrotate_60cb90(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x21) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0060CCD0
void NFS_THISCALL Lrotate_60ccd0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x19) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006354A0
void NFS_THISCALL Lrotate_6354a0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0065CB20
void NFS_THISCALL Lrotate_65cb20(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x29) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00674B70
void NFS_THISCALL Lrotate_674b70(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006759B0
void NFS_THISCALL Lrotate_6759b0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00675B20
void NFS_THISCALL Lrotate_675b20(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006A60C0
void NFS_THISCALL Lrotate_6a60c0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006D9C90
void NFS_THISCALL Lrotate_6d9c90(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x25) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x006EFC90
void NFS_THISCALL Lrotate_6efc90(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0072B4A0
void NFS_THISCALL Lrotate_72b4a0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0074CA70
void NFS_THISCALL Lrotate_74ca70(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x0076B500
void NFS_THISCALL Lrotate_76b500(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00771500
void NFS_THISCALL Lrotate_771500(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x007716F0
void NFS_THISCALL Lrotate_7716f0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x007717A0
void NFS_THISCALL Lrotate_7717a0(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00771E50
void NFS_THISCALL Lrotate_771e50(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}
// 0x00792730
void NFS_THISCALL Lrotate_792730(void* self, void* node) {
    void* const pivot = At<void*>(node, 8);
    At<void*>(node, 8) = At<void*>(pivot, 0);
    if (At<unsigned char>(At<void*>(pivot, 0), 0x15) == 0) {
        At<void*>(At<void*>(pivot, 0), 4) = node;
    }
    At<void*>(pivot, 4) = At<void*>(node, 4);

    void* const head = At<void*>(self, 4);
    if (node == At<void*>(head, 4)) {
        At<void*>(head, 4) = pivot;
    } else if (node == At<void*>(At<void*>(node, 4), 0)) {
        At<void*>(At<void*>(node, 4), 0) = pivot;
    } else {
        At<void*>(At<void*>(node, 4), 8) = pivot;
    }

    At<void*>(pivot, 0) = node;
    At<void*>(node, 4) = pivot;
}



// _Erase(_Node*): поддерево выбрасывается без перебалансировки.
// Рекурсия направо, итерация налево, узел возвращается в пул уже
// после того, как ушло его правое поддерево. Проверка на ноль
// перед возвратом — это _Freenode, отказывающийся от нулевого
// указателя; на дереве, построенном аллокатором, она не срабатывает.
// 0x00504560
void NFS_THISCALL EraseSubtree_504560(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_504560(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x00504A20
void NFS_THISCALL EraseSubtree_504a20(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_504a20(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x00594610
void NFS_THISCALL EraseSubtree_594610(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_594610(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, memory::kStlTag);
        }
    }
}
// 0x00594660
void NFS_THISCALL EraseSubtree_594660(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_594660(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, memory::kStlTag);
        }
    }
}
// 0x005946B0
void NFS_THISCALL EraseSubtree_5946b0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x11) == 0) {
        EraseSubtree_5946b0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x14, memory::kStlTag);
        }
    }
}
// 0x005E5ED0
void NFS_THISCALL EraseSubtree_5e5ed0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_5e5ed0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x005E5F90
void NFS_THISCALL EraseSubtree_5e5f90(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x21) == 0) {
        EraseSubtree_5e5f90(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x24, nullptr);
        }
    }
}
// 0x005E6020
void NFS_THISCALL EraseSubtree_5e6020(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_5e6020(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x0060C630
void NFS_THISCALL EraseSubtree_60c630(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_60c630(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x0060CE50
void NFS_THISCALL EraseSubtree_60ce50(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x19) == 0) {
        EraseSubtree_60ce50(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x1c, nullptr);
        }
    }
}
// 0x0063FE40
void NFS_THISCALL EraseSubtree_63fe40(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_63fe40(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, memory::kStlTag);
        }
    }
}
// 0x00655BF0
void NFS_THISCALL EraseSubtree_655bf0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x29) == 0) {
        EraseSubtree_655bf0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x30, nullptr);
        }
    }
}
// 0x00674B20
void NFS_THISCALL EraseSubtree_674b20(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_674b20(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x00675D00
void NFS_THISCALL EraseSubtree_675d00(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_675d00(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x00675D70
void NFS_THISCALL EraseSubtree_675d70(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_675d70(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x006A6070
void NFS_THISCALL EraseSubtree_6a6070(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_6a6070(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x006EFC40
void NFS_THISCALL EraseSubtree_6efc40(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_6efc40(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x007263F0
void NFS_THISCALL EraseSubtree_7263f0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_7263f0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x0074CA20
void NFS_THISCALL EraseSubtree_74ca20(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_74ca20(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x0076B3A0
void NFS_THISCALL EraseSubtree_76b3a0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_76b3a0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x0076B7D0
void NFS_THISCALL EraseSubtree_76b7d0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_76b7d0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x00772180
void NFS_THISCALL EraseSubtree_772180(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_772180(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x007721E0
void NFS_THISCALL EraseSubtree_7721e0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_7721e0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}
// 0x00772240
void NFS_THISCALL EraseSubtree_772240(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0xf) == 0) {
        EraseSubtree_772240(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x10, nullptr);
        }
    }
}
// 0x00779EA0
void NFS_THISCALL EraseSubtree_779ea0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_779ea0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, memory::kStlTag);
        }
    }
}
// 0x00794EF0
void NFS_THISCALL EraseSubtree_794ef0(void* self, void* root) {
    void* node = root;
    while (At<unsigned char>(node, 0x15) == 0) {
        EraseSubtree_794ef0(self, At<void*>(node, 8));
        void* const dead = node;
        node = At<void*>(node, 0);
        if (dead != nullptr) {
            memory::PoolFree(dead, 0x18, nullptr);
        }
    }
}

// _Buynode: три ссылки, значение в два dword'а, цвет и признак
// листа. Отказ аллокатора возвращает ноль, ничего не записав, и
// вызывающий этого не проверяет.
// 0x00504830
void* NFS_STDCALL Buynode_504830(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x00504930
void* NFS_STDCALL Buynode_504930(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x0058B2F0
void* NFS_STDCALL Buynode_58b2f0(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, memory::kStlTag);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x0058B450
void* NFS_STDCALL Buynode_58b450(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, memory::kStlTag);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x005E6A70
void* NFS_STDCALL Buynode_5e6a70(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x005E6C80
void* NFS_STDCALL Buynode_5e6c80(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x0060CB00
void* NFS_STDCALL Buynode_60cb00(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x0063FED0
void* NFS_STDCALL Buynode_63fed0(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, memory::kStlTag);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x00675A50
void* NFS_STDCALL Buynode_675a50(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x00675BC0
void* NFS_STDCALL Buynode_675bc0(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x0067AB40
void* NFS_STDCALL Buynode_67ab40(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x006B10C0
void* NFS_STDCALL Buynode_6b10c0(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x006F3C70
void* NFS_STDCALL Buynode_6f3c70(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x0072B600
void* NFS_STDCALL Buynode_72b600(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x0074CC20
void* NFS_STDCALL Buynode_74cc20(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x00771B90
void* NFS_STDCALL Buynode_771b90(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, memory::kStlTag);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x00771D60
void* NFS_STDCALL Buynode_771d60(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x00771EF0
void* NFS_STDCALL Buynode_771ef0(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x00772070
void* NFS_STDCALL Buynode_772070(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}
// 0x007927F0
void* NFS_STDCALL Buynode_7927f0(void* left, void* parent, void* right,
                              const unsigned* value, unsigned char color) {
    void* const node = memory::PoolAlloc(0x18, nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    At<void*>(node, 0) = left;
    At<void*>(node, 8) = right;
    At<void*>(node, 4) = parent;
    At<unsigned>(node, 0xc) = value[0];
    At<unsigned>(node, 0x10) = value[1];
    At<unsigned char>(node, 0x14) = color;
    At<unsigned char>(node, 0x15) = 0;
    return node;
}

// lower_bound, отдающий итератор через скрытый первый аргумент.
// Сравнение беззнаковое.
// 0x00456570
void** NFS_THISCALL LowerBound_456570(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x21) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x21) == 0);
    }
    *out = bound;
    return out;
}
// 0x00506690
void** NFS_THISCALL LowerBound_506690(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x005066D0
void** NFS_THISCALL LowerBound_5066d0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x005943E0
void** NFS_THISCALL LowerBound_5943e0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x00594430
void** NFS_THISCALL LowerBound_594430(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x00594480
void** NFS_THISCALL LowerBound_594480(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x11) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x11) == 0);
    }
    *out = bound;
    return out;
}
// 0x005EA680
void** NFS_THISCALL LowerBound_5ea680(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x005EA6C0
void** NFS_THISCALL LowerBound_5ea6c0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x21) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x21) == 0);
    }
    *out = bound;
    return out;
}
// 0x005EA700
void** NFS_THISCALL LowerBound_5ea700(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x005EA790
void** NFS_THISCALL LowerBound_5ea790(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x21) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x21) == 0);
    }
    *out = bound;
    return out;
}
// 0x0060FE50
void** NFS_THISCALL LowerBound_60fe50(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x0060FEB0
void** NFS_THISCALL LowerBound_60feb0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x21) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x21) == 0);
    }
    *out = bound;
    return out;
}
// 0x0060FF50
void** NFS_THISCALL LowerBound_60ff50(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x19) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x19) == 0);
    }
    *out = bound;
    return out;
}
// 0x0063FD20
void** NFS_THISCALL LowerBound_63fd20(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x0065DD50
void** NFS_THISCALL LowerBound_65dd50(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x29) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0x10) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x29) == 0);
    }
    *out = bound;
    return out;
}
// 0x0065DDA0
void** NFS_THISCALL LowerBound_65dda0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x0065DDF0
void** NFS_THISCALL LowerBound_65ddf0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x1d) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x1d) == 0);
    }
    *out = bound;
    return out;
}
// 0x0067A6F0
void** NFS_THISCALL LowerBound_67a6f0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x0067A730
void** NFS_THISCALL LowerBound_67a730(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x0067A7C0
void** NFS_THISCALL LowerBound_67a7c0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x0067A800
void** NFS_THISCALL LowerBound_67a800(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x006B0FD0
void** NFS_THISCALL LowerBound_6b0fd0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x006B1010
void** NFS_THISCALL LowerBound_6b1010(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x006DD590
void** NFS_THISCALL LowerBound_6dd590(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x25) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x25) == 0);
    }
    *out = bound;
    return out;
}
// 0x006F3BE0
void** NFS_THISCALL LowerBound_6f3be0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x0072D1F0
void** NFS_THISCALL LowerBound_72d1f0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x00779DF0
void** NFS_THISCALL LowerBound_779df0(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x00779E40
void** NFS_THISCALL LowerBound_779e40(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}
// 0x00779F00
void** NFS_THISCALL LowerBound_779f00(void* self, void** out, const unsigned* key) {
    void* bound = At<void*>(self, 4);
    void* node = At<void*>(bound, 4);
    if (At<unsigned char>(node, 0x15) == 0) {
        const unsigned wanted = *key;
        do {
            if (At<unsigned>(node, 0xc) >= wanted) {
                bound = node;
                node = At<void*>(node, 0);
            } else {
                node = At<void*>(node, 8);
            }
        } while (At<unsigned char>(node, 0x15) == 0);
    }
    *out = bound;
    return out;
}

// clear() списка: кольцо замыкается на страже, счётчик
// обнуляется, и узлы уходят в пул по одному.
// 0x0045B1E0
void NFS_THISCALL ListClear_45b1e0(void* self) {
    static_cast<attrib::List*>(self)->Clear();
}
// 0x0045B260
void NFS_THISCALL ListClear_45b260(void* self) {
    static_cast<attrib::List*>(self)->Clear();
}
// 0x0046F880
void NFS_THISCALL ListClear_46f880(void* self) {
    // Keep the original raw frame, publications and physical call replies.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push edi\n\t"
        "mov edi,ecx\n\t"
        "mov ecx,DWORD PTR [edi+0x4]\n\t"
        "mov eax,DWORD PTR [ecx]\n\t"
        "mov DWORD PTR [ecx],ecx\n\t"
        "mov ecx,DWORD PTR [edi+0x4]\n\t"
        "mov DWORD PTR [ecx+0x4],ecx\n\t"
        "cmp eax,DWORD PTR [edi+0x4]\n\t"
        "mov DWORD PTR [edi+0x8],0x0\n\t"
        "je .Lcamera_provider_46f8b9_%=\n\t"
        "push esi\n\t"
        "lea ecx,[ecx+0x0]\n\t"
        ".Lcamera_provider_46f8a0_%=:\n\t"
        "mov esi,DWORD PTR [eax]\n\t"
        "push 0x0\n\t"
        "push 0xc\n\t"
        "push eax\n\t"
        "mov ecx,OFFSET FLAT:" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        "call " NFS_ASM_CODE(6095728) "\n\t"
        "cmp esi,DWORD PTR [edi+0x4]\n\t"
        "mov eax,esi\n\t"
        "jne .Lcamera_provider_46f8a0_%=\n\t"
        "pop esi\n\t"
        ".Lcamera_provider_46f8b9_%=:\n\t"
        "pop edi\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
// 0x00478FC0
void NFS_THISCALL ListClear_478fc0(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x0048C1E0
void NFS_THISCALL ListClear_48c1e0(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x004BFC60
void NFS_THISCALL ListClear_4bfc60(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x30, nullptr);
        node = next;
    }
}
// 0x004C0780
void NFS_THISCALL ListClear_4c0780(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x10, nullptr);
        node = next;
    }
}
// 0x004C0800
void NFS_THISCALL ListClear_4c0800(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x004EA770
void NFS_THISCALL ListClear_4ea770(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x005E5C10
void NFS_THISCALL ListClear_5e5c10(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x005E6990
void NFS_THISCALL ListClear_5e6990(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x0060C450
void NFS_THISCALL ListClear_60c450(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x0060C540
void NFS_THISCALL ListClear_60c540(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x00629550
void NFS_THISCALL ListClear_629550(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x1c, nullptr);
        node = next;
    }
}
// 0x00635210
void NFS_THISCALL ListClear_635210(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x24, nullptr);
        node = next;
    }
}
// 0x0066DD70
void NFS_THISCALL ListClear_66dd70(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x00674280
void NFS_THISCALL ListClear_674280(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x14, nullptr);
        node = next;
    }
}
// 0x00675870
void NFS_THISCALL ListClear_675870(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x34, nullptr);
        node = next;
    }
}
// 0x00675910
void NFS_THISCALL ListClear_675910(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x006A5150
void NFS_THISCALL ListClear_6a5150(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x006A62A0
void NFS_THISCALL ListClear_6a62a0(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x00705390
void NFS_THISCALL ListClear_705390(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x18, nullptr);
        node = next;
    }
}
// 0x007053D0
void NFS_THISCALL ListClear_7053d0(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x00705500
void NFS_THISCALL ListClear_705500(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0xc, nullptr);
        node = next;
    }
}
// 0x0076A9F0
void NFS_THISCALL ListClear_76a9f0(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x10, nullptr);
        node = next;
    }
}
// 0x00771120
void NFS_THISCALL ListClear_771120(void* self) {
    void* const head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    At<void*>(head, 0) = head;
    At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
    At<unsigned>(self, 8) = 0;
    while (node != At<void*>(self, 4)) {
        void* const next = At<void*>(node, 0);
        memory::PoolFree(node, 0x48, nullptr);
        node = next;
    }
}

// erase(first, last). Стирание всего дерева целиком — отдельная
// ветка: она узнаётся по сравнению first с самым левым узлом и
// last со стражем, и уходит в _Erase без перебалансировки.
// Иначе узлы стираются по одному, и шаг вперёд вычисляется
// ДО стирания — оригинал развернул ++iterator здесь на месте,
// и это тот же самый шаг, что в Inc выше.
// Итератор, который возвращает стирание одного узла, выброшен:
// оригинал складывает его в стековый слот собственного второго
// аргумента и больше туда не смотрит.
// 0x005F3C20
void** NFS_THISCALL EraseRange_5f3c20(void* self, void** out, void* first, void* last) {
    void* const head = At<void*>(self, 4);
    if (first == At<void*>(head, 0) && last == head) {
        ::nfs::Named<EraseSubtreeFn>(&::nfs::race::Erase_5f2530)(self, At<void*>(head, 4));
        At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
        At<unsigned>(self, 8) = 0;
        At<void*>(At<void*>(self, 4), 0) = At<void*>(self, 4);
        At<void*>(At<void*>(self, 4), 8) = At<void*>(self, 4);
        *out = At<void*>(At<void*>(self, 4), 0);
        return out;
    }

    while (first != last) {
        void* const dead = first;
        if (At<unsigned char>(first, 0x21) == 0) {
            void* const right = At<void*>(first, 8);
            if (At<unsigned char>(right, 0x21) == 0) {
                first = right;
                for (void* next = At<void*>(first, 0);
                     At<unsigned char>(next, 0x21) == 0;
                     next = At<void*>(first, 0)) {
                    first = next;
                }
            } else {
                void* parent = At<void*>(first, 4);
                while (At<unsigned char>(parent, 0x21) == 0 &&
                       first == At<void*>(parent, 8)) {
                    first = parent;
                    parent = At<void*>(parent, 4);
                }
                first = parent;
            }
        }
        void* discarded;
        CodeAt<EraseNodeFn>(0x005f0980)(self, &discarded, dead);
    }
    *out = first;
    return out;
}
// 0x005FA300
void** NFS_THISCALL EraseRange_5fa300(void* self, void** out, void* first, void* last) {
    void* const head = At<void*>(self, 4);
    if (first == At<void*>(head, 0) && last == head) {
        ::nfs::Named<EraseSubtreeFn>(&::nfs::race::Erase_5f9b50)(self, At<void*>(head, 4));
        At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
        At<unsigned>(self, 8) = 0;
        At<void*>(At<void*>(self, 4), 0) = At<void*>(self, 4);
        At<void*>(At<void*>(self, 4), 8) = At<void*>(self, 4);
        *out = At<void*>(At<void*>(self, 4), 0);
        return out;
    }

    while (first != last) {
        void* const dead = first;
        if (At<unsigned char>(first, 0x1d) == 0) {
            void* const right = At<void*>(first, 8);
            if (At<unsigned char>(right, 0x1d) == 0) {
                first = right;
                for (void* next = At<void*>(first, 0);
                     At<unsigned char>(next, 0x1d) == 0;
                     next = At<void*>(first, 0)) {
                    first = next;
                }
            } else {
                void* parent = At<void*>(first, 4);
                while (At<unsigned char>(parent, 0x1d) == 0 &&
                       first == At<void*>(parent, 8)) {
                    first = parent;
                    parent = At<void*>(parent, 4);
                }
                first = parent;
            }
        }
        void* discarded;
        CodeAt<EraseNodeFn>(0x005f9850)(self, &discarded, dead);
    }
    *out = first;
    return out;
}
// 0x0061CC70
void** NFS_THISCALL EraseRange_61cc70(void* self, void** out, void* first, void* last) {
    void* const head = At<void*>(self, 4);
    if (first == At<void*>(head, 0) && last == head) {
        ::nfs::lua::BindingValueTree::DestroySubtree(
            static_cast<::nfs::containers::OrderedTreeLinks*>(At<void*>(head, 4)));
        At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
        At<unsigned>(self, 8) = 0;
        At<void*>(At<void*>(self, 4), 0) = At<void*>(self, 4);
        At<void*>(At<void*>(self, 4), 8) = At<void*>(self, 4);
        *out = At<void*>(At<void*>(self, 4), 0);
        return out;
    }

    while (first != last) {
        void* const dead = first;
        if (At<unsigned char>(first, 0x21) == 0) {
            void* const right = At<void*>(first, 8);
            if (At<unsigned char>(right, 0x21) == 0) {
                first = right;
                for (void* next = At<void*>(first, 0);
                     At<unsigned char>(next, 0x21) == 0;
                     next = At<void*>(first, 0)) {
                    first = next;
                }
            } else {
                void* parent = At<void*>(first, 4);
                while (At<unsigned char>(parent, 0x21) == 0 &&
                       first == At<void*>(parent, 8)) {
                    first = parent;
                    parent = At<void*>(parent, 4);
                }
                first = parent;
            }
        }
        void* discarded;
        CodeAt<EraseNodeFn>(0x00616de0)(self, &discarded, dead);
    }
    *out = first;
    return out;
}
// 0x006E3340
void** NFS_THISCALL EraseRange_6e3340(void* self, void** out, void* first, void* last) {
    void* const head = At<void*>(self, 4);
    if (first == At<void*>(head, 0) && last == head) {
        ::nfs::Named<EraseSubtreeFn>(&::nfs::world::Erase_6e2930)(self, At<void*>(head, 4));
        At<void*>(At<void*>(self, 4), 4) = At<void*>(self, 4);
        At<unsigned>(self, 8) = 0;
        At<void*>(At<void*>(self, 4), 0) = At<void*>(self, 4);
        At<void*>(At<void*>(self, 4), 8) = At<void*>(self, 4);
        *out = At<void*>(At<void*>(self, 4), 0);
        return out;
    }

    while (first != last) {
        void* const dead = first;
        if (At<unsigned char>(first, 0x25) == 0) {
            void* const right = At<void*>(first, 8);
            if (At<unsigned char>(right, 0x25) == 0) {
                first = right;
                for (void* next = At<void*>(first, 0);
                     At<unsigned char>(next, 0x25) == 0;
                     next = At<void*>(first, 0)) {
                    first = next;
                }
            } else {
                void* parent = At<void*>(first, 4);
                while (At<unsigned char>(parent, 0x25) == 0 &&
                       first == At<void*>(parent, 8)) {
                    first = parent;
                    parent = At<void*>(parent, 4);
                }
                first = parent;
            }
        }
        void* discarded;
        CodeAt<EraseNodeFn>(0x006e2c20)(self, &discarded, dead);
    }
    *out = first;
    return out;
}

// insert(value) -> pair<iterator, bool>. Спуск запоминает последнее
// решение «меньше» отдельным байтом, и оно же уходит в _Insert
// флагом стороны. Оригинал передаёт этот байт в dword-слоте, три
// старших байта которого — мусор от `push ecx` в прологе; читается
// он как bool, что видно по соседнему вызову, где на том же месте
// стоит чистая единица.
// Сравнение беззнаковое (setb/jae). Ключ уже есть — возвращается
// найденный итератор и false, ничего не выделяя.
// 0x005F84A0
void* NFS_THISCALL InsertUnique_5f84a0(void* self, void* out, const unsigned* value) {
    void* parent = At<void*>(self, 4);
    void* node = At<void*>(parent, 4);
    unsigned char less = 1;
    while (At<unsigned char>(node, 0x21) == 0) {
        less = *value < At<unsigned>(node, 0xc) ? 1 : 0;
        parent = node;
        node = less != 0 ? At<void*>(node, 0) : At<void*>(node, 8);
    }

    void* where = parent;
    if (less != 0) {
        if (parent == At<void*>(At<void*>(self, 4), 0)) {
            void* slot = where;
            At<void*>(out, 0) =
                *InsertAt<Ins_5f79d0>(self, &slot, 1, parent, value);
            At<unsigned char>(out, 4) = 1;
            return out;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&where)->Previous(
            ::nfs::containers::OrderedTreeNilByte::Byte21);
    }

    if (At<unsigned>(where, 0xc) < *value) {
        void* slot = where;
        At<void*>(out, 0) =
            *InsertAt<Ins_5f79d0>(self, &slot, less, parent, value);
        At<unsigned char>(out, 4) = 1;
        return out;
    }
    At<void*>(out, 0) = where;
    At<unsigned char>(out, 4) = 0;
    return out;
}
// 0x0061F7E0
void* NFS_THISCALL InsertUnique_61f7e0(void* self, void* out, const unsigned* value) {
    void* parent = At<void*>(self, 4);
    void* node = At<void*>(parent, 4);
    unsigned char less = 1;
    while (At<unsigned char>(node, 0x21) == 0) {
        less = *value < At<unsigned>(node, 0xc) ? 1 : 0;
        parent = node;
        node = less != 0 ? At<void*>(node, 0) : At<void*>(node, 8);
    }

    void* where = parent;
    if (less != 0) {
        if (parent == At<void*>(At<void*>(self, 4), 0)) {
            void* slot = where;
            At<void*>(out, 0) =
                *InsertAt<Ins_61f200>(self, &slot, 1, parent, value);
            At<unsigned char>(out, 4) = 1;
            return out;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&where)->Previous(
            ::nfs::containers::OrderedTreeNilByte::Byte21);
    }

    if (At<unsigned>(where, 0xc) < *value) {
        void* slot = where;
        At<void*>(out, 0) =
            *InsertAt<Ins_61f200>(self, &slot, less, parent, value);
        At<unsigned char>(out, 4) = 1;
        return out;
    }
    At<void*>(out, 0) = where;
    At<unsigned char>(out, 4) = 0;
    return out;
}
}  // namespace nfs::stl

namespace nfs::attrib {
// 0x006E3A00
MaterialInsertResult* NFS_THISCALL MaterialTreeEntries::InsertUnique(
    MaterialTree* self, MaterialInsertResult* out, const MaterialValue* value) {
    using ::nfs::stl::At;
    auto* const header = reinterpret_cast<::nfs::stl::StaticTreeHeader*>(self);
    void* parent = header->field_04;
    void* node = At<void*>(parent, 4);
    unsigned char less = 1;
    while (At<unsigned char>(node, 0x25) == 0) {
        less = value->key < At<unsigned>(node, 0xc) ? 1 : 0;
        parent = node;
        node = less != 0 ? At<void*>(node, 0) : At<void*>(node, 8);
    }

    void* where = parent;
    if (less != 0) {
        if (parent == At<void*>(header->field_04, 0)) {
            void* slot = where;
            At<void*>(out, 0) =
                *::nfs::stl::InsertAt<::nfs::stl::Ins_6e3050>(self, &slot, 1, parent, &value->key);
            At<unsigned char>(out, 4) = 1;
            return out;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&where)->Previous(
            ::nfs::containers::OrderedTreeNilByte::Byte25);
    }

    if (At<unsigned>(where, 0xc) < value->key) {
        void* slot = where;
        At<void*>(out, 0) =
            *::nfs::stl::InsertAt<::nfs::stl::Ins_6e3050>(self, &slot, less, parent, &value->key);
        At<unsigned char>(out, 4) = 1;
        return out;
    }
    At<void*>(out, 0) = where;
    At<unsigned char>(out, 4) = 0;
    return out;
}

}  // namespace nfs::attrib

namespace nfs::stl {
// clear() через erase(first, last): диапазон стирается общей
// функцией, затем освобождается сам блок и обе ссылки обнуляются.
// Итератор, который erase возвращает, вызывающему не нужен — он
// уходит в стековый слот и там остаётся.
// 0x006E3D00
void NFS_THISCALL ClearAll_6e3d00(void* self) {
    void* discarded;
    void* const block = At<void*>(self, 4);
    EraseRange_6e3340(self, &discarded, At<void*>(block, 0), block);
    void* const dead = At<void*>(self, 4);
    if (dead != nullptr) {
        memory::PoolFree(dead, 0x28, memory::kStlTag);
    }
    At<void*>(self, 4) = nullptr;
    At<void*>(self, 8) = nullptr;
}
// 0x006E4310
void NFS_THISCALL ClearAll_6e4310(void* self) {
    void* discarded;
    void* const block = At<void*>(self, 4);
    EraseRange_6e3340(self, &discarded, At<void*>(block, 0), block);
    void* const dead = At<void*>(self, 4);
    if (dead != nullptr) {
        memory::PoolFree(dead, 0x28, memory::kStlTag);
    }
    At<void*>(self, 4) = nullptr;
    At<void*>(self, 8) = nullptr;
}
// 0x006E4480
void NFS_THISCALL ClearAll_6e4480(void* self) {
    void* discarded;
    void* const block = At<void*>(self, 4);
    EraseRange_6e3340(self, &discarded, At<void*>(block, 0), block);
    void* const dead = At<void*>(self, 4);
    if (dead != nullptr) {
        memory::PoolFree(dead, 0x28, memory::kStlTag);
    }
    At<void*>(self, 4) = nullptr;
    At<void*>(self, 8) = nullptr;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005003e0, nfs::stl::Rrotate_5003e0);
NFS_DIAGNOSTIC_CODE(0x005003e0, nfs::stl::Rrotate_5003e0);
NFS_BIND_CODE(0x00504790, nfs::stl::Rrotate_504790);
NFS_DIAGNOSTIC_CODE(0x00504790, nfs::stl::Rrotate_504790);
NFS_BIND_CODE(0x0058b290, nfs::stl::Rrotate_58b290);
NFS_DIAGNOSTIC_CODE(0x0058b290, nfs::stl::Rrotate_58b290);
NFS_BIND_CODE(0x0058b3f0, nfs::stl::Rrotate_58b3f0);
NFS_DIAGNOSTIC_CODE(0x0058b3f0, nfs::stl::Rrotate_58b3f0);
NFS_BIND_CODE(0x0058b550, nfs::stl::Rrotate_58b550);
NFS_DIAGNOSTIC_CODE(0x0058b550, nfs::stl::Rrotate_58b550);
NFS_BIND_CODE(0x005debb0, nfs::stl::Rrotate_5debb0);
NFS_DIAGNOSTIC_CODE(0x005debb0, nfs::stl::Rrotate_5debb0);
NFS_BIND_CODE(0x005ded90, nfs::stl::Rrotate_5ded90);
NFS_DIAGNOSTIC_CODE(0x005ded90, nfs::stl::Rrotate_5ded90);
NFS_BIND_CODE(0x005e6890, nfs::stl::Rrotate_5e6890);
NFS_DIAGNOSTIC_CODE(0x005e6890, nfs::stl::Rrotate_5e6890);
NFS_BIND_CODE(0x005e6b30, nfs::stl::Rrotate_5e6b30);
NFS_DIAGNOSTIC_CODE(0x005e6b30, nfs::stl::Rrotate_5e6b30);
NFS_BIND_CODE(0x005e6d60, nfs::stl::Rrotate_5e6d60);
NFS_DIAGNOSTIC_CODE(0x005e6d60, nfs::stl::Rrotate_5e6d60);
NFS_BIND_CODE(0x00608920, nfs::stl::Rrotate_608920);
NFS_DIAGNOSTIC_CODE(0x00608920, nfs::stl::Rrotate_608920);
NFS_BIND_CODE(0x00609370, nfs::stl::Rrotate_609370);
NFS_DIAGNOSTIC_CODE(0x00609370, nfs::stl::Rrotate_609370);
NFS_BIND_CODE(0x0060cbf0, nfs::stl::Rrotate_60cbf0);
NFS_DIAGNOSTIC_CODE(0x0060cbf0, nfs::stl::Rrotate_60cbf0);
NFS_BIND_CODE(0x006297c0, nfs::stl::Rrotate_6297c0);
NFS_DIAGNOSTIC_CODE(0x006297c0, nfs::stl::Rrotate_6297c0);
NFS_BIND_CODE(0x006550f0, nfs::stl::Rrotate_6550f0);
NFS_DIAGNOSTIC_CODE(0x006550f0, nfs::stl::Rrotate_6550f0);
NFS_BIND_CODE(0x0066d5b0, nfs::stl::Rrotate_66d5b0);
NFS_DIAGNOSTIC_CODE(0x0066d5b0, nfs::stl::Rrotate_66d5b0);
NFS_BIND_CODE(0x0066e410, nfs::stl::Rrotate_66e410);
NFS_DIAGNOSTIC_CODE(0x0066e410, nfs::stl::Rrotate_66e410);
NFS_BIND_CODE(0x0066e4d0, nfs::stl::Rrotate_66e4d0);
NFS_DIAGNOSTIC_CODE(0x0066e4d0, nfs::stl::Rrotate_66e4d0);
NFS_BIND_CODE(0x00695180, nfs::stl::Rrotate_695180);
NFS_DIAGNOSTIC_CODE(0x00695180, nfs::stl::Rrotate_695180);
NFS_BIND_CODE(0x006d9cf0, nfs::stl::Rrotate_6d9cf0);
NFS_DIAGNOSTIC_CODE(0x006d9cf0, nfs::stl::Rrotate_6d9cf0);
NFS_BIND_CODE(0x006eb320, nfs::stl::Rrotate_6eb320);
NFS_DIAGNOSTIC_CODE(0x006eb320, nfs::stl::Rrotate_6eb320);
NFS_BIND_CODE(0x00726160, nfs::stl::Rrotate_726160);
NFS_DIAGNOSTIC_CODE(0x00726160, nfs::stl::Rrotate_726160);
NFS_BIND_CODE(0x0073f730, nfs::stl::Rrotate_73f730);
NFS_DIAGNOSTIC_CODE(0x0073f730, nfs::stl::Rrotate_73f730);
NFS_BIND_CODE(0x0076a020, nfs::stl::Rrotate_76a020);
NFS_DIAGNOSTIC_CODE(0x0076a020, nfs::stl::Rrotate_76a020);
NFS_BIND_CODE(0x0076a5c0, nfs::stl::Rrotate_76a5c0);
NFS_DIAGNOSTIC_CODE(0x0076a5c0, nfs::stl::Rrotate_76a5c0);
NFS_BIND_CODE(0x0076a780, nfs::stl::Rrotate_76a780);
NFS_DIAGNOSTIC_CODE(0x0076a780, nfs::stl::Rrotate_76a780);
NFS_BIND_CODE(0x0076afb0, nfs::stl::Rrotate_76afb0);
NFS_DIAGNOSTIC_CODE(0x0076afb0, nfs::stl::Rrotate_76afb0);
NFS_BIND_CODE(0x0076b5a0, nfs::stl::Rrotate_76b5a0);
NFS_DIAGNOSTIC_CODE(0x0076b5a0, nfs::stl::Rrotate_76b5a0);
NFS_BIND_CODE(0x00792790, nfs::stl::Rrotate_792790);
NFS_DIAGNOSTIC_CODE(0x00792790, nfs::stl::Rrotate_792790);
NFS_BIND_CODE(0x00504730, nfs::stl::Lrotate_504730);
NFS_DIAGNOSTIC_CODE(0x00504730, nfs::stl::Lrotate_504730);
NFS_BIND_CODE(0x00504890, nfs::stl::Lrotate_504890);
NFS_DIAGNOSTIC_CODE(0x00504890, nfs::stl::Lrotate_504890);
NFS_BIND_CODE(0x0058b230, nfs::stl::Lrotate_58b230);
NFS_DIAGNOSTIC_CODE(0x0058b230, nfs::stl::Lrotate_58b230);
NFS_BIND_CODE(0x0058b390, nfs::stl::Lrotate_58b390);
NFS_DIAGNOSTIC_CODE(0x0058b390, nfs::stl::Lrotate_58b390);
NFS_BIND_CODE(0x0058b4f0, nfs::stl::Lrotate_58b4f0);
NFS_DIAGNOSTIC_CODE(0x0058b4f0, nfs::stl::Lrotate_58b4f0);
NFS_BIND_CODE(0x005e5f20, nfs::stl::Lrotate_5e5f20);
NFS_DIAGNOSTIC_CODE(0x005e5f20, nfs::stl::Lrotate_5e5f20);
NFS_BIND_CODE(0x005e6070, nfs::stl::Lrotate_5e6070);
NFS_DIAGNOSTIC_CODE(0x005e6070, nfs::stl::Lrotate_5e6070);
NFS_BIND_CODE(0x005e6830, nfs::stl::Lrotate_5e6830);
NFS_DIAGNOSTIC_CODE(0x005e6830, nfs::stl::Lrotate_5e6830);
NFS_BIND_CODE(0x005e6ad0, nfs::stl::Lrotate_5e6ad0);
NFS_DIAGNOSTIC_CODE(0x005e6ad0, nfs::stl::Lrotate_5e6ad0);
NFS_BIND_CODE(0x005e6d00, nfs::stl::Lrotate_5e6d00);
NFS_DIAGNOSTIC_CODE(0x005e6d00, nfs::stl::Lrotate_5e6d00);
NFS_BIND_CODE(0x0060c680, nfs::stl::Lrotate_60c680);
NFS_DIAGNOSTIC_CODE(0x0060c680, nfs::stl::Lrotate_60c680);
NFS_BIND_CODE(0x0060cb90, nfs::stl::Lrotate_60cb90);
NFS_DIAGNOSTIC_CODE(0x0060cb90, nfs::stl::Lrotate_60cb90);
NFS_BIND_CODE(0x0060ccd0, nfs::stl::Lrotate_60ccd0);
NFS_DIAGNOSTIC_CODE(0x0060ccd0, nfs::stl::Lrotate_60ccd0);
NFS_BIND_CODE(0x006354a0, nfs::stl::Lrotate_6354a0);
NFS_DIAGNOSTIC_CODE(0x006354a0, nfs::stl::Lrotate_6354a0);
NFS_BIND_CODE(0x0065cb20, nfs::stl::Lrotate_65cb20);
NFS_DIAGNOSTIC_CODE(0x0065cb20, nfs::stl::Lrotate_65cb20);
NFS_BIND_CODE(0x00674b70, nfs::stl::Lrotate_674b70);
NFS_DIAGNOSTIC_CODE(0x00674b70, nfs::stl::Lrotate_674b70);
NFS_BIND_CODE(0x006759b0, nfs::stl::Lrotate_6759b0);
NFS_DIAGNOSTIC_CODE(0x006759b0, nfs::stl::Lrotate_6759b0);
NFS_BIND_CODE(0x00675b20, nfs::stl::Lrotate_675b20);
NFS_DIAGNOSTIC_CODE(0x00675b20, nfs::stl::Lrotate_675b20);
NFS_BIND_CODE(0x006a60c0, nfs::stl::Lrotate_6a60c0);
NFS_DIAGNOSTIC_CODE(0x006a60c0, nfs::stl::Lrotate_6a60c0);
NFS_BIND_CODE(0x006d9c90, nfs::stl::Lrotate_6d9c90);
NFS_DIAGNOSTIC_CODE(0x006d9c90, nfs::stl::Lrotate_6d9c90);
NFS_BIND_CODE(0x006efc90, nfs::stl::Lrotate_6efc90);
NFS_DIAGNOSTIC_CODE(0x006efc90, nfs::stl::Lrotate_6efc90);
NFS_BIND_CODE(0x0072b4a0, nfs::stl::Lrotate_72b4a0);
NFS_DIAGNOSTIC_CODE(0x0072b4a0, nfs::stl::Lrotate_72b4a0);
NFS_BIND_CODE(0x0074ca70, nfs::stl::Lrotate_74ca70);
NFS_DIAGNOSTIC_CODE(0x0074ca70, nfs::stl::Lrotate_74ca70);
NFS_BIND_CODE(0x0076b500, nfs::stl::Lrotate_76b500);
NFS_DIAGNOSTIC_CODE(0x0076b500, nfs::stl::Lrotate_76b500);
NFS_BIND_CODE(0x00771500, nfs::stl::Lrotate_771500);
NFS_DIAGNOSTIC_CODE(0x00771500, nfs::stl::Lrotate_771500);
NFS_BIND_CODE(0x007716f0, nfs::stl::Lrotate_7716f0);
NFS_DIAGNOSTIC_CODE(0x007716f0, nfs::stl::Lrotate_7716f0);
NFS_BIND_CODE(0x007717a0, nfs::stl::Lrotate_7717a0);
NFS_DIAGNOSTIC_CODE(0x007717a0, nfs::stl::Lrotate_7717a0);
NFS_BIND_CODE(0x00771e50, nfs::stl::Lrotate_771e50);
NFS_DIAGNOSTIC_CODE(0x00771e50, nfs::stl::Lrotate_771e50);
NFS_BIND_CODE(0x00792730, nfs::stl::Lrotate_792730);
NFS_DIAGNOSTIC_CODE(0x00792730, nfs::stl::Lrotate_792730);
NFS_BIND_CODE(0x00504560, nfs::stl::EraseSubtree_504560);
NFS_DIAGNOSTIC_CODE(0x00504560, nfs::stl::EraseSubtree_504560);
NFS_BIND_CODE(0x00504a20, nfs::stl::EraseSubtree_504a20);
NFS_DIAGNOSTIC_CODE(0x00504a20, nfs::stl::EraseSubtree_504a20);
NFS_BIND_CODE(0x00594610, nfs::stl::EraseSubtree_594610);
NFS_DIAGNOSTIC_CODE(0x00594610, nfs::stl::EraseSubtree_594610);
NFS_BIND_CODE(0x00594660, nfs::stl::EraseSubtree_594660);
NFS_DIAGNOSTIC_CODE(0x00594660, nfs::stl::EraseSubtree_594660);
NFS_BIND_CODE(0x005946b0, nfs::stl::EraseSubtree_5946b0);
NFS_DIAGNOSTIC_CODE(0x005946b0, nfs::stl::EraseSubtree_5946b0);
NFS_BIND_CODE(0x005e5ed0, nfs::stl::EraseSubtree_5e5ed0);
NFS_DIAGNOSTIC_CODE(0x005e5ed0, nfs::stl::EraseSubtree_5e5ed0);
NFS_BIND_CODE(0x005e5f90, nfs::stl::EraseSubtree_5e5f90);
NFS_DIAGNOSTIC_CODE(0x005e5f90, nfs::stl::EraseSubtree_5e5f90);
NFS_BIND_CODE(0x005e6020, nfs::stl::EraseSubtree_5e6020);
NFS_DIAGNOSTIC_CODE(0x005e6020, nfs::stl::EraseSubtree_5e6020);
NFS_BIND_CODE(0x0060c630, nfs::stl::EraseSubtree_60c630);
NFS_DIAGNOSTIC_CODE(0x0060c630, nfs::stl::EraseSubtree_60c630);
NFS_BIND_CODE(0x0060ce50, nfs::stl::EraseSubtree_60ce50);
NFS_DIAGNOSTIC_CODE(0x0060ce50, nfs::stl::EraseSubtree_60ce50);
NFS_BIND_CODE(0x0063fe40, nfs::stl::EraseSubtree_63fe40);
NFS_DIAGNOSTIC_CODE(0x0063fe40, nfs::stl::EraseSubtree_63fe40);
NFS_BIND_CODE(0x00655bf0, nfs::stl::EraseSubtree_655bf0);
NFS_DIAGNOSTIC_CODE(0x00655bf0, nfs::stl::EraseSubtree_655bf0);
NFS_BIND_CODE(0x00674b20, nfs::stl::EraseSubtree_674b20);
NFS_DIAGNOSTIC_CODE(0x00674b20, nfs::stl::EraseSubtree_674b20);
NFS_BIND_CODE(0x00675d00, nfs::stl::EraseSubtree_675d00);
NFS_DIAGNOSTIC_CODE(0x00675d00, nfs::stl::EraseSubtree_675d00);
NFS_BIND_CODE(0x00675d70, nfs::stl::EraseSubtree_675d70);
NFS_DIAGNOSTIC_CODE(0x00675d70, nfs::stl::EraseSubtree_675d70);
NFS_BIND_CODE(0x006a6070, nfs::stl::EraseSubtree_6a6070);
NFS_DIAGNOSTIC_CODE(0x006a6070, nfs::stl::EraseSubtree_6a6070);
NFS_BIND_CODE(0x006efc40, nfs::stl::EraseSubtree_6efc40);
NFS_DIAGNOSTIC_CODE(0x006efc40, nfs::stl::EraseSubtree_6efc40);
NFS_BIND_CODE(0x007263f0, nfs::stl::EraseSubtree_7263f0);
NFS_DIAGNOSTIC_CODE(0x007263f0, nfs::stl::EraseSubtree_7263f0);
NFS_BIND_CODE(0x0074ca20, nfs::stl::EraseSubtree_74ca20);
NFS_DIAGNOSTIC_CODE(0x0074ca20, nfs::stl::EraseSubtree_74ca20);
NFS_BIND_CODE(0x0076b3a0, nfs::stl::EraseSubtree_76b3a0);
NFS_DIAGNOSTIC_CODE(0x0076b3a0, nfs::stl::EraseSubtree_76b3a0);
NFS_BIND_CODE(0x0076b7d0, nfs::stl::EraseSubtree_76b7d0);
NFS_DIAGNOSTIC_CODE(0x0076b7d0, nfs::stl::EraseSubtree_76b7d0);
NFS_BIND_CODE(0x00772180, nfs::stl::EraseSubtree_772180);
NFS_DIAGNOSTIC_CODE(0x00772180, nfs::stl::EraseSubtree_772180);
NFS_BIND_CODE(0x007721e0, nfs::stl::EraseSubtree_7721e0);
NFS_DIAGNOSTIC_CODE(0x007721e0, nfs::stl::EraseSubtree_7721e0);
NFS_BIND_CODE(0x00772240, nfs::stl::EraseSubtree_772240);
NFS_DIAGNOSTIC_CODE(0x00772240, nfs::stl::EraseSubtree_772240);
NFS_BIND_CODE(0x00779ea0, nfs::stl::EraseSubtree_779ea0);
NFS_DIAGNOSTIC_CODE(0x00779ea0, nfs::stl::EraseSubtree_779ea0);
NFS_BIND_CODE(0x00794ef0, nfs::stl::EraseSubtree_794ef0);
NFS_DIAGNOSTIC_CODE(0x00794ef0, nfs::stl::EraseSubtree_794ef0);
NFS_BIND_CODE(0x00504830, nfs::stl::Buynode_504830);
NFS_DIAGNOSTIC_CODE(0x00504830, nfs::stl::Buynode_504830);
NFS_BIND_CODE(0x00504930, nfs::stl::Buynode_504930);
NFS_DIAGNOSTIC_CODE(0x00504930, nfs::stl::Buynode_504930);
NFS_BIND_CODE(0x0058b2f0, nfs::stl::Buynode_58b2f0);
NFS_DIAGNOSTIC_CODE(0x0058b2f0, nfs::stl::Buynode_58b2f0);
NFS_BIND_CODE(0x0058b450, nfs::stl::Buynode_58b450);
NFS_DIAGNOSTIC_CODE(0x0058b450, nfs::stl::Buynode_58b450);
NFS_BIND_CODE(0x005e6a70, nfs::stl::Buynode_5e6a70);
NFS_DIAGNOSTIC_CODE(0x005e6a70, nfs::stl::Buynode_5e6a70);
NFS_BIND_CODE(0x005e6c80, nfs::stl::Buynode_5e6c80);
NFS_DIAGNOSTIC_CODE(0x005e6c80, nfs::stl::Buynode_5e6c80);
NFS_BIND_CODE(0x0060cb00, nfs::stl::Buynode_60cb00);
NFS_DIAGNOSTIC_CODE(0x0060cb00, nfs::stl::Buynode_60cb00);
NFS_BIND_CODE(0x0063fed0, nfs::stl::Buynode_63fed0);
NFS_DIAGNOSTIC_CODE(0x0063fed0, nfs::stl::Buynode_63fed0);
NFS_BIND_CODE(0x00675a50, nfs::stl::Buynode_675a50);
NFS_DIAGNOSTIC_CODE(0x00675a50, nfs::stl::Buynode_675a50);
NFS_BIND_CODE(0x00675bc0, nfs::stl::Buynode_675bc0);
NFS_DIAGNOSTIC_CODE(0x00675bc0, nfs::stl::Buynode_675bc0);
NFS_BIND_CODE(0x0067ab40, nfs::stl::Buynode_67ab40);
NFS_DIAGNOSTIC_CODE(0x0067ab40, nfs::stl::Buynode_67ab40);
NFS_BIND_CODE(0x006b10c0, nfs::stl::Buynode_6b10c0);
NFS_DIAGNOSTIC_CODE(0x006b10c0, nfs::stl::Buynode_6b10c0);
NFS_BIND_CODE(0x006f3c70, nfs::stl::Buynode_6f3c70);
NFS_DIAGNOSTIC_CODE(0x006f3c70, nfs::stl::Buynode_6f3c70);
NFS_BIND_CODE(0x0072b600, nfs::stl::Buynode_72b600);
NFS_DIAGNOSTIC_CODE(0x0072b600, nfs::stl::Buynode_72b600);
NFS_BIND_CODE(0x0074cc20, nfs::stl::Buynode_74cc20);
NFS_DIAGNOSTIC_CODE(0x0074cc20, nfs::stl::Buynode_74cc20);
NFS_BIND_CODE(0x00771b90, nfs::stl::Buynode_771b90);
NFS_DIAGNOSTIC_CODE(0x00771b90, nfs::stl::Buynode_771b90);
NFS_BIND_CODE(0x00771d60, nfs::stl::Buynode_771d60);
NFS_DIAGNOSTIC_CODE(0x00771d60, nfs::stl::Buynode_771d60);
NFS_BIND_CODE(0x00771ef0, nfs::stl::Buynode_771ef0);
NFS_DIAGNOSTIC_CODE(0x00771ef0, nfs::stl::Buynode_771ef0);
NFS_BIND_CODE(0x00772070, nfs::stl::Buynode_772070);
NFS_DIAGNOSTIC_CODE(0x00772070, nfs::stl::Buynode_772070);
NFS_BIND_CODE(0x007927f0, nfs::stl::Buynode_7927f0);
NFS_DIAGNOSTIC_CODE(0x007927f0, nfs::stl::Buynode_7927f0);
NFS_BIND_CODE(0x00456570, nfs::stl::LowerBound_456570);
NFS_DIAGNOSTIC_CODE(0x00456570, nfs::stl::LowerBound_456570);
NFS_BIND_CODE(0x00506690, nfs::stl::LowerBound_506690);
NFS_DIAGNOSTIC_CODE(0x00506690, nfs::stl::LowerBound_506690);
NFS_BIND_CODE(0x005066d0, nfs::stl::LowerBound_5066d0);
NFS_DIAGNOSTIC_CODE(0x005066d0, nfs::stl::LowerBound_5066d0);
NFS_BIND_CODE(0x005943e0, nfs::stl::LowerBound_5943e0);
NFS_DIAGNOSTIC_CODE(0x005943e0, nfs::stl::LowerBound_5943e0);
NFS_BIND_CODE(0x00594430, nfs::stl::LowerBound_594430);
NFS_DIAGNOSTIC_CODE(0x00594430, nfs::stl::LowerBound_594430);
NFS_BIND_CODE(0x00594480, nfs::stl::LowerBound_594480);
NFS_DIAGNOSTIC_CODE(0x00594480, nfs::stl::LowerBound_594480);
NFS_BIND_CODE(0x005ea680, nfs::stl::LowerBound_5ea680);
NFS_DIAGNOSTIC_CODE(0x005ea680, nfs::stl::LowerBound_5ea680);
NFS_BIND_CODE(0x005ea6c0, nfs::stl::LowerBound_5ea6c0);
NFS_DIAGNOSTIC_CODE(0x005ea6c0, nfs::stl::LowerBound_5ea6c0);
NFS_BIND_CODE(0x005ea700, nfs::stl::LowerBound_5ea700);
NFS_DIAGNOSTIC_CODE(0x005ea700, nfs::stl::LowerBound_5ea700);
NFS_BIND_CODE(0x005ea790, nfs::stl::LowerBound_5ea790);
NFS_DIAGNOSTIC_CODE(0x005ea790, nfs::stl::LowerBound_5ea790);
NFS_BIND_CODE(0x0060fe50, nfs::stl::LowerBound_60fe50);
NFS_DIAGNOSTIC_CODE(0x0060fe50, nfs::stl::LowerBound_60fe50);
NFS_BIND_CODE(0x0060feb0, nfs::stl::LowerBound_60feb0);
NFS_DIAGNOSTIC_CODE(0x0060feb0, nfs::stl::LowerBound_60feb0);
NFS_BIND_CODE(0x0060ff50, nfs::stl::LowerBound_60ff50);
NFS_DIAGNOSTIC_CODE(0x0060ff50, nfs::stl::LowerBound_60ff50);
NFS_BIND_CODE(0x0063fd20, nfs::stl::LowerBound_63fd20);
NFS_DIAGNOSTIC_CODE(0x0063fd20, nfs::stl::LowerBound_63fd20);
NFS_BIND_CODE(0x0065dd50, nfs::stl::LowerBound_65dd50);
NFS_DIAGNOSTIC_CODE(0x0065dd50, nfs::stl::LowerBound_65dd50);
NFS_BIND_CODE(0x0065dda0, nfs::stl::LowerBound_65dda0);
NFS_DIAGNOSTIC_CODE(0x0065dda0, nfs::stl::LowerBound_65dda0);
NFS_BIND_CODE(0x0065ddf0, nfs::stl::LowerBound_65ddf0);
NFS_DIAGNOSTIC_CODE(0x0065ddf0, nfs::stl::LowerBound_65ddf0);
NFS_BIND_CODE(0x0067a6f0, nfs::stl::LowerBound_67a6f0);
NFS_DIAGNOSTIC_CODE(0x0067a6f0, nfs::stl::LowerBound_67a6f0);
NFS_BIND_CODE(0x0067a730, nfs::stl::LowerBound_67a730);
NFS_DIAGNOSTIC_CODE(0x0067a730, nfs::stl::LowerBound_67a730);
NFS_BIND_CODE(0x0067a7c0, nfs::stl::LowerBound_67a7c0);
NFS_DIAGNOSTIC_CODE(0x0067a7c0, nfs::stl::LowerBound_67a7c0);
NFS_BIND_CODE(0x0067a800, nfs::stl::LowerBound_67a800);
NFS_DIAGNOSTIC_CODE(0x0067a800, nfs::stl::LowerBound_67a800);
NFS_BIND_CODE(0x006b0fd0, nfs::stl::LowerBound_6b0fd0);
NFS_DIAGNOSTIC_CODE(0x006b0fd0, nfs::stl::LowerBound_6b0fd0);
NFS_BIND_CODE(0x006b1010, nfs::stl::LowerBound_6b1010);
NFS_DIAGNOSTIC_CODE(0x006b1010, nfs::stl::LowerBound_6b1010);
NFS_BIND_CODE(0x006dd590, nfs::stl::LowerBound_6dd590);
NFS_DIAGNOSTIC_CODE(0x006dd590, nfs::stl::LowerBound_6dd590);
NFS_BIND_CODE(0x006f3be0, nfs::stl::LowerBound_6f3be0);
NFS_DIAGNOSTIC_CODE(0x006f3be0, nfs::stl::LowerBound_6f3be0);
NFS_BIND_CODE(0x0072d1f0, nfs::stl::LowerBound_72d1f0);
NFS_DIAGNOSTIC_CODE(0x0072d1f0, nfs::stl::LowerBound_72d1f0);
NFS_BIND_CODE(0x00779df0, nfs::stl::LowerBound_779df0);
NFS_DIAGNOSTIC_CODE(0x00779df0, nfs::stl::LowerBound_779df0);
NFS_BIND_CODE(0x00779e40, nfs::stl::LowerBound_779e40);
NFS_DIAGNOSTIC_CODE(0x00779e40, nfs::stl::LowerBound_779e40);
NFS_BIND_CODE(0x00779f00, nfs::stl::LowerBound_779f00);
NFS_DIAGNOSTIC_CODE(0x00779f00, nfs::stl::LowerBound_779f00);
NFS_BIND_CODE(0x0045b1e0, nfs::stl::ListClear_45b1e0);
NFS_DIAGNOSTIC_CODE(0x0045b1e0, nfs::stl::ListClear_45b1e0);
NFS_BIND_CODE(0x0045b260, nfs::stl::ListClear_45b260);
NFS_DIAGNOSTIC_CODE(0x0045b260, nfs::stl::ListClear_45b260);
NFS_BIND_CODE(0x0046f880, nfs::stl::ListClear_46f880);
NFS_DIAGNOSTIC_CODE(0x0046f880, nfs::stl::ListClear_46f880);
NFS_BIND_CODE(0x00478fc0, nfs::stl::ListClear_478fc0);
NFS_DIAGNOSTIC_CODE(0x00478fc0, nfs::stl::ListClear_478fc0);
NFS_BIND_CODE(0x0048c1e0, nfs::stl::ListClear_48c1e0);
NFS_DIAGNOSTIC_CODE(0x0048c1e0, nfs::stl::ListClear_48c1e0);
NFS_BIND_CODE(0x004bfc60, nfs::stl::ListClear_4bfc60);
NFS_DIAGNOSTIC_CODE(0x004bfc60, nfs::stl::ListClear_4bfc60);
NFS_BIND_CODE(0x004c0780, nfs::stl::ListClear_4c0780);
NFS_DIAGNOSTIC_CODE(0x004c0780, nfs::stl::ListClear_4c0780);
NFS_BIND_CODE(0x004c0800, nfs::stl::ListClear_4c0800);
NFS_DIAGNOSTIC_CODE(0x004c0800, nfs::stl::ListClear_4c0800);
NFS_BIND_CODE(0x004ea770, nfs::stl::ListClear_4ea770);
NFS_DIAGNOSTIC_CODE(0x004ea770, nfs::stl::ListClear_4ea770);
NFS_BIND_CODE(0x005e5c10, nfs::stl::ListClear_5e5c10);
NFS_DIAGNOSTIC_CODE(0x005e5c10, nfs::stl::ListClear_5e5c10);
NFS_BIND_CODE(0x005e6990, nfs::stl::ListClear_5e6990);
NFS_DIAGNOSTIC_CODE(0x005e6990, nfs::stl::ListClear_5e6990);
NFS_BIND_CODE(0x0060c450, nfs::stl::ListClear_60c450);
NFS_DIAGNOSTIC_CODE(0x0060c450, nfs::stl::ListClear_60c450);
NFS_BIND_CODE(0x0060c540, nfs::stl::ListClear_60c540);
NFS_DIAGNOSTIC_CODE(0x0060c540, nfs::stl::ListClear_60c540);
NFS_BIND_CODE(0x00629550, nfs::stl::ListClear_629550);
NFS_DIAGNOSTIC_CODE(0x00629550, nfs::stl::ListClear_629550);
NFS_BIND_CODE(0x00635210, nfs::stl::ListClear_635210);
NFS_DIAGNOSTIC_CODE(0x00635210, nfs::stl::ListClear_635210);
NFS_BIND_CODE(0x0066dd70, nfs::stl::ListClear_66dd70);
NFS_DIAGNOSTIC_CODE(0x0066dd70, nfs::stl::ListClear_66dd70);
NFS_BIND_CODE(0x00674280, nfs::stl::ListClear_674280);
NFS_DIAGNOSTIC_CODE(0x00674280, nfs::stl::ListClear_674280);
NFS_BIND_CODE(0x00675870, nfs::stl::ListClear_675870);
NFS_DIAGNOSTIC_CODE(0x00675870, nfs::stl::ListClear_675870);
NFS_BIND_CODE(0x00675910, nfs::stl::ListClear_675910);
NFS_DIAGNOSTIC_CODE(0x00675910, nfs::stl::ListClear_675910);
NFS_BIND_CODE(0x006a5150, nfs::stl::ListClear_6a5150);
NFS_DIAGNOSTIC_CODE(0x006a5150, nfs::stl::ListClear_6a5150);
NFS_BIND_CODE(0x006a62a0, nfs::stl::ListClear_6a62a0);
NFS_DIAGNOSTIC_CODE(0x006a62a0, nfs::stl::ListClear_6a62a0);
NFS_BIND_CODE(0x00705390, nfs::stl::ListClear_705390);
NFS_DIAGNOSTIC_CODE(0x00705390, nfs::stl::ListClear_705390);
NFS_BIND_CODE(0x007053d0, nfs::stl::ListClear_7053d0);
NFS_DIAGNOSTIC_CODE(0x007053d0, nfs::stl::ListClear_7053d0);
NFS_BIND_CODE(0x00705500, nfs::stl::ListClear_705500);
NFS_DIAGNOSTIC_CODE(0x00705500, nfs::stl::ListClear_705500);
NFS_BIND_CODE(0x0076a9f0, nfs::stl::ListClear_76a9f0);
NFS_DIAGNOSTIC_CODE(0x0076a9f0, nfs::stl::ListClear_76a9f0);
NFS_BIND_CODE(0x00771120, nfs::stl::ListClear_771120);
NFS_DIAGNOSTIC_CODE(0x00771120, nfs::stl::ListClear_771120);
NFS_BIND_CODE(0x005f3c20, nfs::stl::EraseRange_5f3c20);
NFS_DIAGNOSTIC_CODE(0x005f3c20, nfs::stl::EraseRange_5f3c20);
NFS_BIND_CODE(0x005fa300, nfs::stl::EraseRange_5fa300);
NFS_DIAGNOSTIC_CODE(0x005fa300, nfs::stl::EraseRange_5fa300);
NFS_BIND_CODE(0x0061cc70, nfs::stl::EraseRange_61cc70);
NFS_DIAGNOSTIC_CODE(0x0061cc70, nfs::stl::EraseRange_61cc70);
NFS_BIND_CODE(0x006e3340, nfs::stl::EraseRange_6e3340);
NFS_DIAGNOSTIC_CODE(0x006e3340, nfs::stl::EraseRange_6e3340);
NFS_BIND_CODE(0x005f84a0, nfs::stl::InsertUnique_5f84a0);
NFS_DIAGNOSTIC_CODE(0x005f84a0, nfs::stl::InsertUnique_5f84a0);
NFS_BIND_CODE(0x0061f7e0, nfs::stl::InsertUnique_61f7e0);
NFS_DIAGNOSTIC_CODE(0x0061f7e0, nfs::stl::InsertUnique_61f7e0);
NFS_BIND_CODE(0x006e3a00, nfs::attrib::MaterialTreeEntries::InsertUnique);
NFS_DIAGNOSTIC_CODE(0x006e3a00, nfs::attrib::MaterialTreeEntries::InsertUnique);
NFS_BIND_CODE(0x006e3d00, nfs::stl::ClearAll_6e3d00);
NFS_DIAGNOSTIC_CODE(0x006e3d00, nfs::stl::ClearAll_6e3d00);
NFS_BIND_CODE(0x006e4310, nfs::stl::ClearAll_6e4310);
NFS_DIAGNOSTIC_CODE(0x006e4310, nfs::stl::ClearAll_6e4310);
NFS_BIND_CODE(0x006e4480, nfs::stl::ClearAll_6e4480);
NFS_DIAGNOSTIC_CODE(0x006e4480, nfs::stl::ClearAll_6e4480);
