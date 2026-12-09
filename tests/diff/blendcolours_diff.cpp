// Разбор 0x0073AE60 -- смешение нескольких цветов по весам.
//
// Функция считает и никуда не уходит: читает массив цветов, массив весов и
// одну константу образа, а наружу зовёт только `_ftol`. Стенд поэтому
// покрывает её целиком.
//
// Спрашивать надо три вещи, и решётка случайных чисел ни одну из них не
// задаёт. Первая -- порог: цвет пропускается, пока вес не станет больше 1/255,
// и вокруг самого порога стои́т отдельный набор весов. Вторая -- усечение: у
// `_ftol` оно к нулю, а не вниз, поэтому отрицательные веса обязаны быть в
// наборе. Третья -- зажим: он знаковый, и сумма, ушедшая за 0x7FFFFFFF или под
// ноль, кладётся своим младшим байтом, а не нулём; для этого нужны большие
// веса и много цветов.
//
// Четвёртый канал живёт по двум разным правилам, и оба проверяются: при нуле в
// байтовом аргументе он суммируется целым, при единице -- срезается до
// младшего байта и берётся наибольшим.

#include "twin.h"

namespace nfs::world {
unsigned GetBlendColour(const unsigned char* colours,
                                     const float* weights, int count,
                                     unsigned char takeLargest);
}  // namespace nfs::world

namespace {

using ::nfs::diff::CompareWords;
using ::nfs::diff::Constant;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;

using BlendFn = unsigned(const unsigned char*, const float*, int,
                         unsigned char);

const unsigned kMax = 8;

int RunOne(const char* what, unsigned index, const unsigned char* colours,
           const float* weights, int count, unsigned char takeLargest) {
    BlendFn* const original = reinterpret_cast<BlendFn*>(0x0073ae60);

    // Оба набора отдаются каждой стороне своей копией: функция их не пишет, но
    // проверить это дешевле, чем поверить.
    unsigned char ours_colours[kMax * 4];
    unsigned char theirs_colours[kMax * 4];
    float ours_weights[kMax];
    float theirs_weights[kMax];
    memcpy(ours_colours, colours, sizeof ours_colours);
    memcpy(theirs_colours, colours, sizeof theirs_colours);
    memcpy(ours_weights, weights, sizeof ours_weights);
    memcpy(theirs_weights, weights, sizeof theirs_weights);

    const unsigned ours = ::nfs::world::GetBlendColour(
        ours_colours, ours_weights, count, takeLargest);
    const unsigned theirs =
        original(theirs_colours, theirs_weights, count, takeLargest);

    char label[96];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    int bad = CompareWords(label, &ours, &theirs, sizeof ours);

    snprintf(label, sizeof label, "%s[%u](цвета)", what, index);
    bad += CompareWords(label, ours_colours, theirs_colours,
                        sizeof ours_colours);
    snprintf(label, sizeof label, "%s[%u](веса)", what, index);
    bad += CompareWords(label, ours_weights, theirs_weights,
                        sizeof ours_weights);
    return bad;
}

int BlendWeightedColoursCase() {
    int bad = 0;
    unsigned label = 0;

    const float threshold = Constant(0x00899dd0u);

    unsigned char colours[kMax * 4];
    float weights[kMax];

    // Восемь цветов, все разные и все с разными каналами: перепутанный канал
    // виден сразу.
    for (unsigned i = 0; i < kMax; ++i) {
        colours[i * 4 + 0] = static_cast<unsigned char>(0x11u + i * 0x13u);
        colours[i * 4 + 1] = static_cast<unsigned char>(0x27u + i * 0x07u);
        colours[i * 4 + 2] = static_cast<unsigned char>(0x93u - i * 0x11u);
        colours[i * 4 + 3] = static_cast<unsigned char>(0xffu - i * 0x21u);
    }

    // Пустой и однократный вызовы, и обе ветви четвёртого канала.
    for (unsigned mode = 0; mode < 2; ++mode) {
        const unsigned char largest = static_cast<unsigned char>(mode);
        for (unsigned i = 0; i < kMax; ++i) {
            weights[i] = 0.25f;
        }
        for (int count = -1; count <= static_cast<int>(kMax); ++count) {
            bad += RunOne("счёт", label++, colours, weights, count, largest);
        }

        // Веса ровно на пороге, чуть выше и чуть ниже: сторож пропускает
        // строго большие.
        {
            const float around[7] = {0.0f,
                                     kNegZero,
                                     threshold,
                                     threshold * 0.5f,
                                     threshold * 1.5f,
                                     -threshold,
                                     kNaN};
            for (unsigned a = 0; a < 7; ++a) {
                for (unsigned i = 0; i < kMax; ++i) {
                    weights[i] = around[a];
                }
                bad += RunOne("порог", label++, colours, weights, 8, largest);

                // И то же самое, но порог стои́т только на одном весе из
                // восьми: остальные проходят, и видно, какой цвет выпал.
                for (unsigned i = 0; i < kMax; ++i) {
                    weights[i] = 0.3f;
                }
                weights[3] = around[a];
                bad += RunOne("порог у одного", label++, colours, weights, 8,
                              largest);
            }
        }

        // Особые значения по одному весу.
        for (unsigned v = 0; v < kQuietValueCount; ++v) {
            for (unsigned i = 0; i < kMax; ++i) {
                weights[i] = 0.2f;
            }
            weights[2] = kQuietValues[v];
            bad += RunOne("особое", label++, colours, weights, 8, largest);
        }

        // Неудобные доли: усечение к нулю слышно только на них.
        {
            static const float steps[12] = {0.1f,  0.3f,   0.7f,   0.35f,
                                            0.07f, 0.13f,  0.29f,  0.61f,
                                            0.83f, 0.97f,  0.011f, 0.999f};
            for (unsigned s = 0; s < 12; ++s) {
                for (unsigned i = 0; i < kMax; ++i) {
                    weights[i] = steps[(s + i) % 12];
                }
                bad += RunOne("доли", label++, colours, weights, 8, largest);
            }
        }

        // Отрицательные веса: сумма уходит под ноль, и знаковый зажим кладёт
        // её младший байт.
        {
            static const float below[6] = {-0.1f, -1.0f,  -2.5f,
                                           -10.0f, -300.0f, -1.0e9f};
            for (unsigned b = 0; b < 6; ++b) {
                for (unsigned i = 0; i < kMax; ++i) {
                    weights[i] = below[b];
                }
                bad += RunOne("под ноль", label++, colours, weights, 8,
                              largest);

                for (unsigned i = 0; i < kMax; ++i) {
                    weights[i] = 0.4f;
                }
                weights[5] = below[b];
                bad += RunOne("под ноль у одного", label++, colours, weights, 8,
                              largest);
            }
        }

        // Большие веса: сумма перебирает 255 и уходит за границу знакового
        // целого, а четвёртый канал на пути наибольшего срезается до байта.
        {
            static const float above[7] = {1.0f,      2.0f,      17.0f,
                                           255.0f,    70000.0f,  1.0e7f,
                                           1.0e9f};
            for (unsigned a = 0; a < 7; ++a) {
                for (unsigned i = 0; i < kMax; ++i) {
                    weights[i] = above[a];
                }
                bad += RunOne("за границу", label++, colours, weights, 8,
                              largest);
            }
        }

        // Четвёртый канал порознь: наибольший обязан прийти не с первого
        // цвета, а срезание до байта -- перевернуть порядок.
        {
            for (unsigned i = 0; i < kMax; ++i) {
                weights[i] = 0.5f;
                colours[i * 4 + 3] = static_cast<unsigned char>(0x10u + i * 3u);
            }
            bad += RunOne("наибольший в конце", label++, colours, weights, 8,
                          largest);

            for (unsigned i = 0; i < kMax; ++i) {
                weights[i] = 1.0f + static_cast<float>(i);
                colours[i * 4 + 3] = 0x40u;
            }
            bad += RunOne("срезание до байта", label++, colours, weights, 8,
                          largest);

            for (unsigned i = 0; i < kMax; ++i) {
                colours[i * 4 + 3] =
                    static_cast<unsigned char>(0xffu - i * 0x21u);
            }
        }

        // Ноль во всех каналах и 0xFF во всех: концы диапазона байта.
        {
            unsigned char flat[kMax * 4];
            for (unsigned e = 0; e < 2; ++e) {
                memset(flat, e == 0 ? 0x00 : 0xff, sizeof flat);
                for (unsigned i = 0; i < kMax; ++i) {
                    weights[i] = 0.3f;
                }
                bad += RunOne("плоский", label++, flat, weights, 8, largest);
            }
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0073ae60, "BlendWeightedColours", BlendWeightedColoursCase);
