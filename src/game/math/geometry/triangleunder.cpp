#include "game/world/scenery/visible_section_boundaries.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"




// A twenty-third slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x0074B180, a point-against-mesh query.

// Проверено стендом (tests/diff/triangleunder_diff.cpp), 609 разборов,
// расхождений с первого прогона не было.
//
// Стенд пришлось строить иначе прочих: 0x00729BF0 ходит по кольцевому списку
// в глобали 0x009A3B50, зовёт ещё три тела и, найдя узел, перецепляет кольцо,
// — а глобаль эта в стенде читается нулями. Поэтому на время разбора она
// подменяется восемью байтами прямо в образе (`mov eax,ds:слот; ret 0x4`), и
// байты возвращаются на место сразу после. Подменён при этом не наш код и не
// оригинал, а общий для них сосед: обе стороны зовут одну и ту же заглушку и
// получают каждая свою половину пары. Цена подмены записана ниже.
//
//   проверяется усечённая точка, а не исходная      33
//   отдаётся узел вместо треугольника               33
//   обход кольца мимо первого узла                  26
//   вершины без масштаба четверти                   17
//   число вершин четыре вместо трёх                 17
//   точка не умножена на четыре                     11
//   коробка по y нестрогими краями                   6
//   коробка по x нестрогими краями                   2
//   шаг записи шестнадцать байт вместо 0x12          2
//   номер записи прочитан без знака                  2
//   номер узла прочитан словом                       1
//   усечение вниз вместо усечения к нулю             0
//   верх и низ выбраны одной строгостью              0
//   счётчик прочитан один раз                        0
//
// Три нуля, и все три объяснимы без стенда.
//
// Усечение к нулю ненаблюдаемо **по построению**. Коробка считается из тех же
// трёх вершин, что и настоящая проверка, то есть она точная; а усечение к нулю
// сдвигает отрицательную дробную четверть только внутрь. Всякая точка, которую
// оно пропускает, а усечение вниз отбросило бы, лежит в мире строго вне
// треугольника — и 0x00460460 отвечает на неё «нет» в обоих случаях. Само
// усечение читается по `call 0x7C4B80`: это `_ftol`, и другого он не делает.
//
// Строгость выбора крайних значений (`jg` на 0x0074B21E против `jge` на
// 0x0074B232) различает только равные операнды, а на равных операндах обе
// ветви дают одно и то же число. Написано как у оригинала, наблюдаемо — нет.
//
// Счётчик оригинал перечитывает каждый виток (`mov ecx,[ebx+0xc]` на
// 0x0074B36F, внутри петли), и вынесенный в локальную переменную он на нашем
// наборе не расходится: 0x00460460 через переданное ему хранилище не пишет.
// Разница видна была бы только у того, кто пишет туда во время обхода.
//
// Чего стенд не видит вовсе: что тело кладёт в `ecx` и на стек перед вызовом
// 0x00729BF0. После подмены заглушка не смотрит ни на то, ни на другое, и
// свидетельство здесь одно — дизассемблер: `mov ecx,0x9a3b50` на 0x0074B192 и
// `push edi` тем же указателем, что пришёл аргументом, без копии.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00729BF0. Takes the object in ecx and one stack argument -- `ret 0x4` --
// and answers a record or null. Called here on the global at 0x009A3B50 with
// the query point; the original hands it the very same pointer it was handed,
// not a copy.

// 0x00460460. Bare `ret`, three stack arguments cleaned by the caller's
// `add esp,0xc`: the point, the first vertex, and the number of vertices.
// Answers a byte -- the original tests it with `test al,al`. The routine
// strides the vertex array by sixteen (`shl eax,0x4`) and reads only the two
// floats at +0x00 and +0x04 of each entry, so the third float this function
// writes never reaches it; it is written all the same, because the original
// writes it.
using InsideFn = bool (const float* point, const float* vertices,
                               int count);


}  // namespace

// 0x0074B180. `ret 0x4` with the object in ecx: thiscall, one stack argument.
// Answers the address of the triangle the point falls inside, or null.
//
// Three steps.
//
// First, the point is handed to 0x00729BF0 on the global at 0x009A3B50, which
// answers a record carrying a signed word at +0x08. A null record, or a zero
// word, ends the query.
//
// Second, that word selects a mesh out of a circular list rooted at the object
// itself: the link is at +0x00 and the list is walked until it comes back to
// `this`, which is the sentinel. The mesh is the node whose dword at +0x08
// equals the word -- a dword against a sign-extended word, so a mesh whose id
// has the high bit of its low word set only ever matches a record with the
// same sign extension.
//
// Third, the triangles of that mesh are scanned. The mesh carries their count
// at +0x0C and their base at +0x14, and each record is 0x12 bytes:
//
//     +0x00, +0x02, +0x04   the three x coordinates, signed words
//     +0x06, +0x08, +0x0A   the three y coordinates, signed words
//     +0x0C, +0x0E, +0x10   the three z coordinates, signed words
//
// The words are fixed point. x and y are quarter units -- the original scales
// them by 0.25 on the way out and scales the query point by 4.0 on the way in
// -- and z is sixteenths. The query point is converted once, before the loop,
// by `_ftol` after the multiply, so the bounding-box rejection below is an
// integer test in quarter units and the point lands on the low side of every
// boundary it does not sit exactly on: `_ftol` truncates toward zero, so a
// point at -0.1 quarters compares as 0 and one at +0.9 also as 0.
//
// The rejection is a bounding box on both axes, computed per triangle from the
// three words rather than stored: the point must lie between the smallest and
// the largest x, and likewise for y. Only then are the nine words converted to
// floats and 0x00460460 asked the real question, in world units and against
// the original unconverted point rather than the truncated one -- so the
// integer box is a filter and never the answer.
//
// The count is re-read from +0x0C on every turn of the loop, as the original
// does; 0x00460460 is given the mesh's own storage, so a routine that wrote
// through it would be seen on the next turn.
void* NFS_THISCALL HeliSheetManager_FindHeliPoly(void* self,
                                                 const float* point) {
    void* const record = world::FindVisibleSectionBoundary(
        reinterpret_cast<world::SceneryBoundaryLinks*>(&world::VisibleSectionManager::Shared()), point);
    if (record == nullptr) {
        return nullptr;
    }

    const int id = At<short>(record, 0x08u);
    if (id == 0) {
        return nullptr;
    }

    void* mesh = nullptr;
    auto* const manager = static_cast<::nfs::copy::Bss_009B0BC0*>(self);
    for (void* node = manager->field_00; node != self;
         node = At<void*>(node, 0x00u)) {
        if (At<int>(node, 0x08u) == id) {
            mesh = node;
            break;
        }
    }
    if (mesh == nullptr) {
        return nullptr;
    }

    const int x = ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(point[0]) * 4.0f);
    const int y = ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(point[1]) * 4.0f);

    unsigned offset = 0u;
    for (int index = 0; index < At<int>(mesh, 0x0cu); ++index, offset += 0x12u) {
        unsigned char* const triangle = At<unsigned char*>(mesh, 0x14u) + offset;

        const int x0 = At<short>(triangle, 0x00u);
        const int x1 = At<short>(triangle, 0x02u);
        const int x2 = At<short>(triangle, 0x04u);

        int high = x0 > x1 ? x0 : x1;
        if (x2 > high) {
            high = x2;
        }
        int low = x0 >= x1 ? x1 : x0;
        if (low >= x2) {
            low = x2;
        }
        if (x > high || x < low) {
            continue;
        }

        const int y0 = At<short>(triangle, 0x06u);
        const int y1 = At<short>(triangle, 0x08u);
        const int y2 = At<short>(triangle, 0x0au);

        high = y0 > y1 ? y0 : y1;
        if (y2 > high) {
            high = y2;
        }
        low = y0 >= y1 ? y1 : y0;
        if (low >= y2) {
            low = y2;
        }
        if (y > high || y < low) {
            continue;
        }

        // Sixteen bytes to the vertex, twelve of them written: the fourth
        // float of each entry is the padding 0x00460460 strides over and the
        // original never touches it either.
        float vertices[3][4];
        vertices[0][0] = static_cast<float>(x0) * 0.25f;
        vertices[0][1] = static_cast<float>(y0) * 0.25f;
        vertices[0][2] = static_cast<float>(At<short>(triangle, 0x0cu)) * 0.0625f;
        vertices[1][0] = static_cast<float>(x1) * 0.25f;
        vertices[1][1] = static_cast<float>(y1) * 0.25f;
        vertices[1][2] = static_cast<float>(At<short>(triangle, 0x0eu)) * 0.0625f;
        vertices[2][0] = static_cast<float>(x2) * 0.25f;
        vertices[2][1] = static_cast<float>(y2) * 0.25f;
        vertices[2][2] = static_cast<float>(At<short>(triangle, 0x10u)) * 0.0625f;

        if (::nfs::CodeAt<InsideFn>(0x00460460u)(point, &vertices[0][0], 3) != 0) {
            return triangle;
        }
    }

    return nullptr;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0074b180, nfs::math::HeliSheetManager_FindHeliPoly);
NFS_DIAGNOSTIC_CODE(0x0074b180, nfs::math::HeliSheetManager_FindHeliPoly);
