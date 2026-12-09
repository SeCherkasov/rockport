#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/legacy/tyre_forces.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/native_transcendentals.h"
#include <bit>
#if defined(__i386__)
#include "game/math/original_data/objects.h"
#endif


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// A thirty-sixth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x006906B0, the per-wheel tyre force update.
//
// Проверено стендом (tests/diff/tyreforces_diff.cpp), 613 разборов,
// расхождений нет. Заглушек в разборе нет: обход по вызываемым — пять тел
// (0x005CB5D0, 0x0045DED0, 0x006533B0, 0x007C4B80, 0x005C5E80) без единого
// импорта, а кривая бокового сцепления по 0x008F8FC4 размечена в самом образе
// и у обеих сторон одна.
//
// Первый прогон дал 18 расхождений в полях +0xDC и +0xE0 — от одного до
// четырёх младших разрядов, — и оба дефекта были из одного семейства:
// **назвать тип мало**. Тормозной момент оригинал кладёт в слот
// (`fstp DWORD PTR [esp+0x4]` на 0x006906ED) и читает обратно, и его долю
// тоже (`fstp DWORD PTR [esp+0x20]` на 0x00690748); у нас оба выражения были
// написаны через `static_cast<float>` и при -O3 оставались во всю ширину
// сопроцессора. Лечится это только слотом `volatile float`.
//
// Третий слот — накопитель: `fst` на 0x00690765 пишет поле округлённым, но
// широкое значение остаётся на стеке и вторая половина накопления кладётся к
// нему **неокруглённому**, а `fstp` на 0x00690786 округляет уже сумму. Дальше
// `fld DWORD PTR [esi+0xe0]` на 0x006907EB читает поле **обратно**, то есть
// округлённую копию, и делит на радиус именно её.
//
// Каждое несущее утверждение разбора проверено правкой подмены:
//
//   знак хода наоборот                               779
//   пределы круга наоборот                           438
//   знак торможения не переворачивается              437
//   аргументы угла наоборот                          362
//   боковая по знаку хода                            190
//   рябь прибавляется                                180
//   привод округляется                               107
//   предел хода нестрогим                             96
//   сумматор не округляется                           71
//   ход без модуля в угле                             70
//   порог доли нестрогим                              54
//   тормозной момент не округляется                   54
//   скорость складывается с ходом                     52
//   доли 0.75 и 1.5 наоборот                          36
//   доля тормоза не округляется                       18
//   круг трения без порога длины                       6
//   усиление без ограничения                           4
//   круг трения нестрогим                              2
//   нагрузка нестрогим                                 2
//   толчок не округляется                              0
//
// Два из них стои́т прочесть отдельно.
//
// «Круг трения без порога длины» сперва отвечал нулём, и ноль был ложным: при
// пределе сцепления 0 и нагрузке 4000 первое условие круга держалось, а длина
// была велика, так что второе — «длина больше тысячной» — не решало ничего.
// Сцена «круг у нуля» ставит сцепление шины нулевым, моменты нулевыми и
// предел сцепления отрицательным: тогда первое условие держится на любой
// длине, вся длина — это накопитель, поделённый на радиус, и решает ровно
// второе. Правка даёт 6.
//
// «Толчок не округляется» отвечает нулём и остаётся нулём: приёмник у этой
// записи — вещественное поле в памяти, и сама запись в него округляет. Слот
// нужен там, где округлённое значение **несут дальше** (накопитель), а не там,
// где его сразу кладут в поле. Слот, заведённый было и здесь, после этого
// контроля убран — держать в коде машинерию, про которую известно, что она
// ничего не меняет, дороже, чем не держать.
//
// Все числа выше первого прогона контролей сняты до того, как в разбор вошла
// сцена «круг у нуля» (семь разборов), и потому являются оценкой снизу; два
// пересчитанных контроля — «круг трения без порога длины» и «тормозной момент
// не округляется» — сняты уже с ней.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

float ReadFloat(const unsigned char* p) {
    return *reinterpret_cast<const float*>(p);
}

}  // namespace

// 0x006906B0, `ret 0x10` -- thiscall on the wheel state, four stack arguments
// of which the fourth is never read (the one caller, 0x006ADAC3, leaves that
// slot holding whatever `push ecx` put there).  Answers nothing: the caller
// overwrites eax with `mov eax,[edi+0xd8]` two instructions after the `call`.
//
// This is the tyre model for one wheel.  The caller hands it the contact
// velocity resolved into the wheel basis -- `lateral` and `rolling` are two
// dot products against the rows at caller+0x8C/0x90/0x94 -- plus the normal
// load.  What comes out is a two-component force at the contact patch, held
// in +0xD8 (lateral) and +0xDC (longitudinal), clamped to a friction circle.
//
// Fields of the wheel state that this body touches:
//
//     +0xC4  wheel radius; both a divisor for the longitudinal force and the
//            factor that turns the stored angular velocity back into a
//            surface speed at +0xE4
//     +0xC8  drive share, the fraction of the engine torque on this wheel
//     +0xCC  brake share; also the gate that locks the wheel (> 0.5) and the
//            gate that zeroes the angular velocity at the tail (> 0.0)
//     +0xD0  angular velocity, kept as `rolling / radius`
//     +0xD4  normal load, the argument clamped at zero
//     +0xD8  lateral force out
//     +0xDC  longitudinal force out
//     +0xE0  the longitudinal torque integrator -- this is the one field the
//            body both reads and leaves behind for the next frame
//     +0xE4  surface speed error, `radius * previous angular velocity` minus
//            the rolling speed of this frame
//     +0xF0  the rolling velocity of this frame, kept raw
//     +0xF4  the wheel/tyre record; its +0x08 is an array of float rows
//     +0xF8  the drivetrain record; its +0x08 is an array of float rows
//     +0xFC  wheel index, both the row index into those two arrays and the
//            test for "this is wheel one" that scales the lateral force
//     +0x100 byte, set to one when the wheel is locked; never cleared here
//     +0x104 the lateral velocity of this frame, kept raw
//
// Rows read out of the drivetrain array (base +0x08, stride four): the wheel's
// own entry at +0x08, and the shared entry at +0x10.  Both are converted out
// of pound-feet by 1.3558 and then scaled -- by four for the drive torque and
// by ten for the brake torque.
//
// Rows read out of the tyre array (base +0x08, index*4): +0x18 the lateral
// grip coefficient, +0x20 the sliding limit, +0x38 the sticking limit.  The
// two limits are compared against the length of the force vector: once the
// vector is longer than `sticking * load` the whole vector is scaled down to
// `sliding * load`, which is the friction circle.
//
// Two things here are deliberate and easy to lose in a rewrite.
//
// The first is `fst DWORD PTR [esi+0xe0]` at 0x00690765: the integrator is
// rounded to float *for the field* while the register stack keeps the full
// eighty-bit sum, and the second half of the accumulation is added to the
// unrounded value.  The float written the first time is dead -- the second
// store overwrites it -- but it is what the field would hold if anything
// faulted in between, so it is reproduced.
//
// The second is which argument gates which branch.  The sign that flips the
// lateral force at 0x0069083E, and the magnitude that fades it out at
// 0x0069098F, are both the *lateral* velocity read back out of the argument
// slot -- not the slip angle, which lives in the fourth local at [esp+0x10].
// The two are easy to swap when reading, because MSVC 7.1 spills the angle
// into a local while the arguments stay where the caller left them.
void UpdateTyreForces(void* self, const TyreForceTables& tables, float lateral, float rolling, float load) {
    WithPrecision([&]<class Real>() {
    const int index = *tables.index;
    const auto* driveRows = static_cast<const unsigned char*>(tables.driveRows);
    const auto* tyreRows = static_cast<const unsigned char*>(tables.tyreRows);
    // The drive torque stays on the register stack across the four stores
    // below, exactly as the original keeps it in st0.
    // Original operands are F32 loads. Bit patterns keep i686 excess
    // precision from turning decimal literals into unrounded extended values.
    const Real drive =
        static_cast<Real>(ReadFloat(driveRows + 0x08u + index * 4u)) * std::bit_cast<float>(0x3fad8adbu) * 4.0f;
    // `fstp DWORD PTR [esp+0x4]` at 0x006906ED -- the brake torque goes to a
    // stack slot and is read back from it, so it is a float from here on.  The
    // drive torque above has no such store and stays eighty bits wide.
    volatile float brakeTorqueSlot = static_cast<float>(
        static_cast<Real>(ReadFloat(driveRows + 0x10u)) * std::bit_cast<float>(0x3fad8adbu) * 10.0f);
    const float brakeTorque = brakeTorqueSlot;
    const float slidingLimit = ReadFloat(tyreRows + index * 4u + 0x20u);
    const float stickingLimit = ReadFloat(tyreRows + index * 4u + 0x38u);

    At<float>(self, 0xf0u) = rolling;
    At<float>(self, 0x104u) = lateral;

    // `fcomp; test ah,0x41; jne` -- a load that is not strictly positive, and
    // a load that is not a number, both come out as zero.
    At<float>(self, 0xd4u) = (load > 0.0f) ? load : 0.0f;

    // `fstp DWORD PTR [esp+0x20]` at 0x00690748 -- the same again for the share.
    volatile float brakeShareSlot = static_cast<float>(
        static_cast<Real>(brakeTorque) * At<float>(self, 0xccu));
    const float brakeShare = brakeShareSlot;

    Real running = drive * At<float>(self, 0xc8u);
    if (rolling > 0.0f) {
        running = -running;
    }
    running += At<float>(self, 0xe0u);
    // `fst DWORD PTR [esi+0xe0]` at 0x00690765: the first half of the sum is
    // written to the field rounded while the register stack keeps it wide.
    // The store into a float field is a narrowing by itself; what needs a slot
    // is the *value* that is carried on, and that is the one below.
    At<float>(self, 0xe0u) = static_cast<float>(running);

    Real braking = brakeShare;
    if (rolling > 0.0f) {
        braking = -braking;
    }
    volatile float integratorSlot = static_cast<float>(running + braking);
    const float integrator = integratorSlot;
    At<float>(self, 0xe0u) = integrator;

    // The angle of (lateral, |rolling|): the slip angle of the contact patch.
    const float magnitude = (rolling < 0.0f) ? -rolling : rolling;
    const float angle =
        static_cast<float>(TableAngleScrubbed(lateral, magnitude));

    At<float>(self, 0xe4u) = static_cast<float>(
        static_cast<Real>(At<float>(self, 0xc4u)) * At<float>(self, 0xd0u) - rolling);
    // `fld DWORD PTR [esi+0xe0]` at 0x006907EB reads the field back, that is,
    // the rounded copy -- not what the register stack still holds.  That is
    // what `integrator` is; the store below needs no slot of its own, and a
    // control that gave it one changed nothing.
    At<float>(self, 0xdcu) = static_cast<float>(
        static_cast<Real>(integrator) / At<float>(self, 0xc4u));

    const float grip = ReadFloat(tyreRows + index * 4u + 0x18u);
    const float absAngle = (angle < 0.0f) ? -angle : angle;

    // The curve object is a global; the original reaches it by loading the
    // literal straight into ecx.
    const Real sideways =
        static_cast<Real>(tables.lateralGrip->Sample(absAngle)) *
        At<float>(self, 0xd4u) * grip;
    At<float>(self, 0xd8u) = static_cast<float>(sideways);
    if (lateral > 0.0f) {
        At<float>(self, 0xd8u) = static_cast<float>(-sideways);
    }

    if (At<float>(self, 0xccu) > 0.5f) {
        if (*tables.index == 1) {
            At<float>(self, 0xd8u) =
                static_cast<float>(static_cast<Real>(At<float>(self, 0xd8u)) * 0.75f);
        }
        At<unsigned char>(self, 0x100u) = 1;
        // Written as a plain dword zero by the original; the bits are those of
        // 0.0f, and the field is read as a float above, so it is written as a
        // float here and the type of the access stays the same throughout.
        At<float>(self, 0xd0u) = 0.0f;
    } else {
        if (*tables.index == 1) {
            At<float>(self, 0xd8u) =
                static_cast<float>(static_cast<Real>(At<float>(self, 0xd8u)) * 1.5f);
        }
        At<float>(self, 0xd0u) = static_cast<float>(
            static_cast<Real>(rolling) / At<float>(self, 0xc4u));
    }

    const float sideForce = At<float>(self, 0xd8u);
    const float pushForce = At<float>(self, 0xdcu);
    const float squared = static_cast<float>(
        static_cast<Real>(pushForce) * pushForce +
        static_cast<Real>(sideForce) * sideForce);
    const float length = static_cast<float>(::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared));

    // The friction circle.  `jp` on `test ah,0x5` walks past the whole block
    // when the comparison is unordered, so a force vector that has gone to
    // NaN is left exactly as it is rather than being scaled.
    if (static_cast<Real>(stickingLimit) * At<float>(self, 0xd4u) < length &&
        length > std::bit_cast<float>(0x3a83126fu)) {
        const Real ratio =
            static_cast<Real>(slidingLimit) * At<float>(self, 0xd4u) / length;
        At<float>(self, 0xd8u) = static_cast<float>(ratio * At<float>(self, 0xd8u));
        At<float>(self, 0xdcu) = static_cast<float>(ratio * At<float>(self, 0xdcu));
    }

    const float absRolling = (rolling < 0.0f) ? -rolling : rolling;
    if (absRolling > 1.0f) {
        // Rolling: a half-amplitude ripple at one cycle per unit of slip angle
        // is taken out of the longitudinal force.  `fsubr` subtracts the
        // ripple *from* the field, not the other way round.
        At<float>(self, 0xdcu) = static_cast<float>(
            static_cast<Real>(At<float>(self, 0xdcu)) -
            static_cast<Real>(::nfs::Sine(static_cast<Real>(angle) * std::bit_cast<float>(0x40c90fdbu)) * At<float>(self, 0xd8u)) * 0.5f);
    } else {
        // Standing still: the lateral force fades in with the lateral speed,
        // capped at one.  `fcom; test ah,0x5; jnp` keeps the speed only when
        // it is strictly below one and ordered, so a NaN takes the cap.
        const float absLateral = (lateral < 0.0f) ? -lateral : lateral;
        const float gain = (absLateral < 1.0f) ? absLateral : 1.0f;
        At<float>(self, 0xd8u) =
            static_cast<float>(static_cast<Real>(gain) * At<float>(self, 0xd8u));
    }

    // Any brake at all locks the wheel: the angular velocity goes to zero and
    // the surface speed error becomes the whole rolling speed, with the sign
    // of a wheel that is being dragged.  This overwrites the +0xD0 written in
    // either branch above.
    if (At<float>(self, 0xccu) > 0.0f) {
        At<float>(self, 0xd0u) = 0.0f;
        At<float>(self, 0xe4u) = -rolling;
    }
    });
}
#if defined(__i386__)
void NFS_THISCALL UpdateTyreForces_6906b0(void* self, float lateral, float rolling, float load, float) {
    auto* driveOwner = At<void*>(self, 0xf8u);
    auto* tyreOwner = At<void*>(self, 0xf4u);
    TyreForceTables tables{At<void*>(driveOwner,8),At<void*>(tyreOwner,8),
        reinterpret_cast<const SampleTable*>(NFS_AT(data_008F8FC4)), &At<int>(self,0xfcu)};
    UpdateTyreForces(self,tables,lateral,rolling,load);
}
#endif


}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x006906b0, nfs::math::UpdateTyreForces_6906b0);
NFS_DIAGNOSTIC_CODE(0x006906b0, nfs::math::UpdateTyreForces_6906b0);

#endif
