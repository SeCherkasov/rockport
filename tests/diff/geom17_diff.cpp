#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom17.cpp — четырёх подмен семнадцатой полосы:
// развёртка кватерниона в аффинное со шкалой по столбцам, синус и косинус
// шестнадцатибитного поворота собственным рядом оригинала, смешение двух
// четвёрок с приведением к единице и заполнение объекта строками со шкалой.
//
// Наружу полоса не зовёт вовсе.
//
// Ряд синуса проверяется **всеми** шестнадцатью тысячами поворотов, а не
// выборкой: три ветви свёртки (полный оборот, половина со сменой знака и без
// свёртки вовсе) режут окружность по границам, которые из общих соображений
// не угадать, а обход целиком стои́т одну секунду. Не-числа здесь нет по
// построению — угол приходит целым, — и весь вопрос в округлении: из девяти
// степеней четвёртая, шестая и восьмая идут через слот кадра, а нечётные не
// идут.
//
// У смешения проверяются обе ветви внутреннего произведения: при
// неположительном оригинал подмешивает вторую четвёрку со сменой знака.
// Порог стои́т строгим сравнением с нулём, поэтому пара, у которой
// произведение ровно нуль, обязана уйти на вторую ветвь; такие пары в наборе
// есть. Приведение к единице читает четыре составляющие **обратно из
// ответа**, а не со стека, — на нуле длины это даёт бесконечность у обеих
// сторон, и она сверяется тоже.

namespace nfs::math {

void ScaledQuaternionToAffine(const void* scale, const void* quaternion,
                              const void* place, void* result);
void SineAndCosineFromWord(void* sine, void* cosine, unsigned short turn);
void BlendFourAndNormalize(float amount, const void* first, const void* second,
                           void* result);
void NFS_THISCALL SeedScaledRows(void* self, const void* rows,
                                 const void* place, const void* scale);

}  // namespace nfs::math

namespace {

using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x100> g_self;
Twin<0x40> g_first;
Twin<0x40> g_second;
Twin<0x40> g_third;
Twin<0x80> g_out;

void ResetAll() {
    g_self.Fill(0xcd);
    g_first.Fill(0xa5);
    g_second.Fill(0x5a);
    g_third.Fill(0x93);
    g_out.Fill(0x3c);
}

const float kPlain[] = {0.1f,  -0.3f, 0.35f, 0.7f,  0.75f, -2.5f,
                        1.0f,  -1.0f, 0.5f,  3.0f,  -7.5f, 0.0f,
                        0.9f,  1e-8f, 0.25f, -0.6f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// ---------------------------------------------------------- 0x005CA9F0

int ScaledQuaternionToAffineCase() {
    using Fn = void(const void*, const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005ca9f0u);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        for (unsigned part = 0; part < 4; ++part) {
            g_first.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
        }
        for (unsigned part = 0; part < 3; ++part) {
            g_second.Seed(part * 4, kPlain[(base + part + 5) % kPlainCount]);
            g_third.SeedWord(part * 4, 0x40000000u + base * 0x100 + part);
        }
        nfs::math::ScaledQuaternionToAffine(g_second.Ours(), g_first.Ours(),
                                            g_third.Ours(), g_out.Ours());
        original(g_second.Theirs(), g_first.Theirs(), g_third.Theirs(),
                 g_out.Theirs());
        snprintf(name, sizeof name, "ScaledQuaternionToAffine[%u]", base);
        bad += g_out.Compare(name);
        bad += g_first.Compare(name);
        bad += g_second.Compare(name);
        bad += g_third.Compare(name);
    }

    for (unsigned slot = 0; slot < 4; ++slot) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            ResetAll();
            for (unsigned part = 0; part < 4; ++part) {
                g_first.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
            }
            g_first.Seed(slot * 4, kValues[base]);
            for (unsigned part = 0; part < 3; ++part) {
                g_second.Seed(part * 4,
                              kPlain[(base + part + 5) % kPlainCount]);
                g_third.SeedWord(part * 4, 0);
            }
            nfs::math::ScaledQuaternionToAffine(g_second.Ours(), g_first.Ours(),
                                                g_third.Ours(), g_out.Ours());
            original(g_second.Theirs(), g_first.Theirs(), g_third.Theirs(),
                     g_out.Theirs());
            snprintf(name, sizeof name, "ScaledQuaternionToAffine.special[%u.%u]",
                     slot, base);
            bad += g_out.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045DC10

int SineAndCosineFromWordCase() {
    using Fn = void(void*, void*, unsigned short);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045dc10u);

    int bad = 0;
    char name[72];

    for (unsigned turn = 0; turn < 0x10000u; ++turn) {
        ResetAll();
        nfs::math::SineAndCosineFromWord(g_first.Ours(), g_second.Ours(),
                                         static_cast<unsigned short>(turn));
        original(g_first.Theirs(), g_second.Theirs(),
                 static_cast<unsigned short>(turn));
        if (memcmp(g_first.Ours(), g_first.Theirs(), 4) != 0 ||
            memcmp(g_second.Ours(), g_second.Theirs(), 4) != 0) {
            snprintf(name, sizeof name, "SineAndCosineFromWord[0x%04x]", turn);
            bad += g_first.Compare(name);
            bad += g_second.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0048D7D0

int BlendFourAndNormalizeCase() {
    using Fn = void(float, const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048d7d0u);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned step = 1; step < 5; ++step) {
            for (unsigned share = 0; share < 5; ++share) {
                ResetAll();
                for (unsigned part = 0; part < 4; ++part) {
                    g_first.Seed(part * 4,
                                 kPlain[(base + part * step) % kPlainCount]);
                    g_second.Seed(part * 4,
                                  kPlain[(base + 7 + part * step) % kPlainCount]);
                }
                const float amount = kPlain[(base + share * 3) % kPlainCount];

                nfs::math::BlendFourAndNormalize(amount, g_first.Ours(),
                                                 g_second.Ours(),
                                                 g_out.Ours());
                original(amount, g_first.Theirs(), g_second.Theirs(),
                         g_out.Theirs());
                snprintf(name, sizeof name, "BlendFourAndNormalize[%u.%u.%u]",
                         base, step, share);
                bad += g_out.Compare(name);
                bad += g_first.Compare(name);
                bad += g_second.Compare(name);
            }
        }
    }

    // Внутреннее произведение ровно нуль — порог строгий, и такая пара
    // обязана уйти на вторую ветвь. Ортогональные четвёрки строятся руками.
    const float kOrthogonal[4][8] = {
        {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 0.0f, 0.3f, -0.7f, 1.0f, 2.0f},
        {0.5f, 0.5f, 0.0f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
    };
    for (unsigned pair = 0; pair < 4; ++pair) {
        for (unsigned share = 0; share < kPlainCount; ++share) {
            ResetAll();
            for (unsigned part = 0; part < 4; ++part) {
                g_first.Seed(part * 4, kOrthogonal[pair][part]);
                g_second.Seed(part * 4, kOrthogonal[pair][part + 4]);
            }
            const float amount = kPlain[share];

            nfs::math::BlendFourAndNormalize(amount, g_first.Ours(),
                                             g_second.Ours(), g_out.Ours());
            original(amount, g_first.Theirs(), g_second.Theirs(),
                     g_out.Theirs());
            snprintf(name, sizeof name, "BlendFourAndNormalize.zero[%u.%u]",
                     pair, share);
            bad += g_out.Compare(name);
        }
    }

    // Особые значения — по одному на прогон, и в доле смешения тоже.
    for (unsigned slot = 0; slot < 9; ++slot) {
        for (unsigned base = 0; base < kQuietValueCount; ++base) {
            ResetAll();
            for (unsigned part = 0; part < 4; ++part) {
                g_first.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
                g_second.Seed(part * 4,
                              kPlain[(base + 7 + part) % kPlainCount]);
            }
            float amount = kPlain[base % kPlainCount];
            if (slot < 4) {
                g_first.Seed(slot * 4, kQuietValues[base]);
            } else if (slot < 8) {
                g_second.Seed((slot - 4) * 4, kQuietValues[base]);
            } else {
                amount = kQuietValues[base];
            }

            nfs::math::BlendFourAndNormalize(amount, g_first.Ours(),
                                             g_second.Ours(), g_out.Ours());
            original(amount, g_first.Theirs(), g_second.Theirs(),
                     g_out.Theirs());
            snprintf(name, sizeof name, "BlendFourAndNormalize.special[%u.%u]",
                     slot, base);
            bad += g_out.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006E7AB0

int SeedScaledRowsCase() {
    using Fn = void NFS_THISCALL(void*, const void*, const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006e7ab0u);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned step = 1; step < 4; ++step) {
            ResetAll();
            for (unsigned word = 0; word < 12; ++word) {
                g_first.Seed(word * 4,
                             kPlain[(base + word * step) % kPlainCount]);
            }
            for (unsigned part = 0; part < 3; ++part) {
                g_second.SeedWord(part * 4, 0x3f000000u + base + part);
                g_third.Seed(part * 4, kPlain[(base + part + 6) % kPlainCount]);
            }
            nfs::math::SeedScaledRows(g_self.Ours(), g_first.Ours(),
                                      g_second.Ours(), g_third.Ours());
            original(g_self.Theirs(), g_first.Theirs(), g_second.Theirs(),
                     g_third.Theirs());
            snprintf(name, sizeof name, "SeedScaledRows[%u.%u]", base, step);
            bad += g_self.Compare(name);
            bad += g_first.Compare(name);
            bad += g_second.Compare(name);
            bad += g_third.Compare(name);
        }
    }

    // Особые значения в строках и в шкале: перемножаются они попарно, и
    // сигнальное не-число проходит через сопроцессор у обеих сторон.
    for (unsigned slot = 0; slot < 12; ++slot) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            ResetAll();
            for (unsigned word = 0; word < 12; ++word) {
                g_first.Seed(word * 4, kPlain[(base + word) % kPlainCount]);
            }
            for (unsigned part = 0; part < 3; ++part) {
                g_second.SeedWord(part * 4, 0);
                g_third.Seed(part * 4, kPlain[(base + part + 6) % kPlainCount]);
            }
            if (slot < 9) {
                g_first.Seed((slot / 3) * 0x10 + (slot % 3) * 4,
                             kValues[base]);
            } else {
                g_third.Seed((slot - 9) * 4, kValues[base]);
            }
            nfs::math::SeedScaledRows(g_self.Ours(), g_first.Ours(),
                                      g_second.Ours(), g_third.Ours());
            original(g_self.Theirs(), g_first.Theirs(), g_second.Theirs(),
                     g_third.Theirs());
            snprintf(name, sizeof name, "SeedScaledRows.special[%u.%u]", slot,
                     base);
            bad += g_self.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x005ca9f0, "ScaledQuaternionToAffine",
              ScaledQuaternionToAffineCase);
NFS_DIFF_CASE(0x0045dc10, "SineAndCosineFromWord", SineAndCosineFromWordCase);
NFS_DIFF_CASE(0x0048d7d0, "BlendFourAndNormalize", BlendFourAndNormalizeCase);
NFS_DIFF_CASE(0x006e7ab0, "SeedScaledRows", SeedScaledRowsCase);
