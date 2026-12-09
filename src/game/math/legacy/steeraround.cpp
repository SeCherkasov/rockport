#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "game/math/vectors/vector_constants.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool WWorldMath_IntersectCircle(float first_x, float first_y, float second_x, float second_y, float center_x, float center_y, float radius, float* first, float* second);
}  // namespace nfs::math



// 0x00418590 -- which way to go round something in the way.
//
// Two places are offered to aim at: one to each side of the obstacle, out
// along the perpendicular of the heading by `clearance + radius`. Whichever
// of the two is nearer to where we stand wins, and the answer is the unit
// direction from here to it. If the way ahead does not in fact meet the
// obstacle -- 0x00767400 says so, working in the horizontal plane alone --
// the answer is the vector at 0x008A2FB4, which is all zero.
//
// Three things about it are worth writing down.
//
// The heading is used twice and differently. The reach test flattens it -- the
// middle word set to nought -- and makes THAT unit long, because the meeting
// is asked about in two dimensions. The perpendicular afterwards is taken from
// the heading made unit long in all three, which 0x0040FE20 writes back over
// the flattened one. Its arguments are source first and destination second,
// which is the opposite way round from most of the game.
//
// The perpendicular is a cross product with (0,1,0) written out in full,
// multiplies by nought and all: those multiplies decide the sign of a zero and
// carry a NaN through, so they stand as the original wrote them.
//
// And the very first square root is worked out and thrown away. The original
// calls it, so it is called here: it is the only way its side of the register
// stack stays what the original left.

// Проверено стендом (tests/diff/steeraround_diff.cpp), 603 разбора,
// расхождений нет с первого прогона. Обратные правки:
//
//   приведение к единичной длине аргументами наоборот   786
//   выбор места нестрогим сравнением                     15
//   дальний зазор округлён до четырёх байт                2
//   перпендикуляр без умножений на ноль                   0
//   первый корень выброшен                                0
//
// Оба нуля объяснимы и записаны как есть. Не-число до перпендикуляра не
// доходит: 0x0040FE20 на вырожденном входе уходит по своей второй ветви и
// пишет нули, так что умножения на ноль сохранены дизассемблером, а не
// стендом. Выброшенный первый корень не наблюдаем вовсе — его ответ никуда
// не идёт, — и стои́т он здесь только потому, что глубина стека сопроцессора
// у оригинала после него на единицу другая.
//
// Контроль округления ставился дважды, и первая попытка отвечала нулём: она
// была написана как `static_cast<float>` в переменную `long double`, а такое
// приведение GCC при -O3 вправе не исполнять — то самое, из-за чего эти
// подмены и чинятся. Считается только `volatile float`-слот; им и получены
// эти два расхождения.

namespace nfs::math {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005C5E80: `fld; fsqrt; ret`. The answer is left at its full width.
using SqrtFn = long double(float square);

// 0x0040FE20: destination = source made unit long. Source first.
using NormalizeFn = float* (const float* source, float* answer);

// 0x00767400: does the segment from (ax,az) to (bx,bz) come within `radius`
// of (cx,cz)? Two floats are written back through the last two arguments.
using MeetFn = bool(float ax, float az, float bx, float bz, float cx, float cz,
                    float radius, float* first, float* second);

}  // namespace

void SteerAroundObstacle_418590(float* answer, const float* from,
                                const float* heading, float reach,
                                float clearance, const float* around,
                                float radius) {
    // Worked out, and thrown away.
    ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(static_cast<float>(
        (static_cast<long double>(heading[0]) * heading[0] +
         static_cast<long double>(heading[1]) * heading[1]) +
        static_cast<long double>(heading[2]) * heading[2]));

    // The heading flattened. The original copies all three words and then puts
    // an integer nought over the middle one, which is the same bits.
    float aim[3];
    aim[0] = heading[0];
    aim[1] = 0.0f;
    aim[2] = heading[2];
    ::nfs::Named<NormalizeFn>(&::nfs::math::NormaliseIntoGated)(aim, aim);

    // The same sum of squares again, and associated differently: the middle
    // and last words first this time, the first word last.
    const float square = static_cast<float>(
        (static_cast<long double>(heading[1]) * heading[1] +
         static_cast<long double>(heading[2]) * heading[2]) +
        static_cast<long double>(heading[0]) * heading[0]);
    long double stretch = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(square) * reach;
    if (Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) > stretch) {
        stretch = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    }

    const float ahead_x = static_cast<float>(
        static_cast<long double>(aim[0]) * stretch + from[0]);
    const float ahead_z = static_cast<float>(
        static_cast<long double>(aim[2]) * stretch + from[2]);

    float meeting[2];
    if (!::nfs::CodeAt<MeetFn>(0x00767400u)(from[0], from[2], ahead_x, ahead_z,
                                     around[0], around[2], radius, &meeting[1],
                                     &meeting[0])) {
        answer[0] = ::nfs::math::vectorConstants.zeroVector[0];
        answer[1] = ::nfs::math::vectorConstants.zeroVector[1];
        answer[2] = ::nfs::math::vectorConstants.zeroVector[2];
        return;
    }

    // The heading again, this time whole, over the flattened one.
    ::nfs::Named<NormalizeFn>(&::nfs::math::NormaliseIntoGated)(heading, aim);

    // cross((0,1,0), aim), written out with its multiplies by nought.
    const float nought = Global<const float>(NFS_AT(sharedFloatZero));
    const float side_x = static_cast<float>(
        static_cast<long double>(aim[2]) -
        static_cast<long double>(aim[1]) * nought);
    const float side_y = static_cast<float>(
        static_cast<long double>(aim[0]) * nought -
        static_cast<long double>(aim[2]) * nought);
    const float side_z = static_cast<float>(
        static_cast<long double>(aim[1]) * nought - aim[0]);

    const long double out = static_cast<long double>(clearance) + radius;
    const float near_x =
        static_cast<float>(static_cast<long double>(side_x) * out + around[0]);
    const float near_y =
        static_cast<float>(static_cast<long double>(side_y) * out + around[1]);
    const float near_z =
        static_cast<float>(static_cast<long double>(side_z) * out + around[2]);

    const long double back = out * Global<const float>(NFS_AT(earlySharedFloatNegativeOne));  // -1.0f
    const float far_x =
        static_cast<float>(static_cast<long double>(side_x) * back + around[0]);
    const float far_y =
        static_cast<float>(static_cast<long double>(side_y) * back + around[1]);
    const float far_z =
        static_cast<float>(static_cast<long double>(side_z) * back + around[2]);

    // The gap to the near place is spilled a word at a time; the gap to the
    // far one is never spilled at all.
    const float gap_x = static_cast<float>(
        static_cast<long double>(from[0]) - near_x);
    const float gap_y = static_cast<float>(
        static_cast<long double>(from[1]) - near_y);
    const float gap_z = static_cast<float>(
        static_cast<long double>(from[2]) - near_z);

    const long double away_x = static_cast<long double>(from[0]) - far_x;
    const long double away_y = static_cast<long double>(from[1]) - far_y;
    const long double away_z = static_cast<long double>(from[2]) - far_z;
    const float to_far = static_cast<float>(::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
        static_cast<float>((away_z * away_z + away_y * away_y) +
                           away_x * away_x)));
    const long double to_near = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(static_cast<float>(
        (static_cast<long double>(gap_z) * gap_z +
         static_cast<long double>(gap_y) * gap_y) +
        static_cast<long double>(gap_x) * gap_x));

    const bool nearer = to_near < to_far;
    const float chosen_x = nearer ? near_x : far_x;
    const float chosen_y = nearer ? near_y : far_y;
    const float chosen_z = nearer ? near_z : far_z;

    // All three are held before any of them is stored: the answer may be the
    // place we are standing, and the original reads it across its own writes.
    answer[0] =
        static_cast<float>(static_cast<long double>(chosen_x) - from[0]);
    answer[1] =
        static_cast<float>(static_cast<long double>(chosen_y) - from[1]);
    answer[2] =
        static_cast<float>(static_cast<long double>(chosen_z) - from[2]);
    ::nfs::Named<NormalizeFn>(&::nfs::math::NormaliseIntoGated)(answer, answer);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00418590, nfs::math::SteerAroundObstacle_418590);
NFS_DIAGNOSTIC_CODE(0x00418590, nfs::math::SteerAroundObstacle_418590);
