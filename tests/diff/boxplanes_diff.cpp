// Разбор 0x006CF2B0 -- где стои́т коробка относительно шести плоскостей.
//
// Наружу функция уходит один раз, в 0x006BE800, и та живёт внутри образа и
// пишет только в те два угла, что ей дали; наша сторона зовёт её по имени
// (math/geom25.cpp), у которой свой разбор в этом же стенде. Ничего больше
// функция не трогает: плоскости она читает, углы копирует в свой кадр,
// отвечает целым.
//
// Ответов три -- 0, 1, 2, -- и набор ниже обязан провести через каждый:
// коробку целиком внутри, коробку целиком снаружи по каждой из шести
// плоскостей и коробку, пересекающую грань. Отдельно проверяется, куда уходит
// не-число: обе развилки написаны так, что не-числовое расстояние не выводит
// коробку наружу и не помечает её пересекающей, то есть ответ на такой коробке
// -- 2.
//
// Особые значения проверяют развилки, доли -- три округления: середину, полу-
// размер и то, что оригинал делает с ними до сравнения. Радиус и расстояние у
// него широкие, поэтому смесь из неудобных чисел нужна обязательно.

#include "core/original.h"
#include "twin.h"

namespace nfs::render {
int NFS_THISCALL ClassifyBoxAgainstPlanes_6cf2b0(void* self, const void* lowest,
                                                 const void* highest,
                                                 const void* frame);
}  // namespace nfs::render

namespace {

using ::nfs::diff::CompareInt;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;

using ClassifyFn = int NFS_THISCALL(void*, const void*, const void*,
                                    const void*);

struct Inputs {
    float plane[24];
    float lowest[3];
    float highest[3];
    float frame[16];
    bool  with_frame;
};

struct Rig {
    float block[104];  // плоскости начинаются с 0x140, то есть с 80-го слова
    void* self[4];
    float lowest[4];
    float highest[4];
    float frame[16];
};

void Build(Rig& rig, const Inputs& in) {
    memset(&rig, 0, sizeof rig);
    for (unsigned i = 0; i < 24; ++i) {
        rig.block[80 + i] = in.plane[i];
    }
    rig.self[0] = rig.block;
    for (unsigned i = 0; i < 3; ++i) {
        rig.lowest[i] = in.lowest[i];
        rig.highest[i] = in.highest[i];
    }
    for (unsigned i = 0; i < 16; ++i) {
        rig.frame[i] = in.frame[i];
    }
}

int RunOne(const char* what, unsigned index, const Inputs& in) {
    ClassifyFn* const original = reinterpret_cast<ClassifyFn*>(0x006cf2b0);

    Rig mine;
    Build(mine, in);
    const int ours = ::nfs::render::ClassifyBoxAgainstPlanes_6cf2b0(
        mine.self, mine.lowest, mine.highest,
        in.with_frame ? static_cast<const void*>(mine.frame) : nullptr);

    Rig theirs_rig;
    Build(theirs_rig, in);
    const int theirs = original(
        theirs_rig.self, theirs_rig.lowest, theirs_rig.highest,
        in.with_frame ? static_cast<const void*>(theirs_rig.frame) : nullptr);

    return CompareInt(what, index, ours, theirs);
}

// Шесть граней куба со стороной двадцать: внутри n*p + d положительно.
Inputs Base() {
    Inputs in;
    memset(&in, 0, sizeof in);

    const float normals[6][3] = {
        {1.0f, 0.0f, 0.0f},  {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
        {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f},  {0.0f, 0.0f, -1.0f},
    };
    for (unsigned i = 0; i < 6; ++i) {
        in.plane[i * 4 + 0] = normals[i][0];
        in.plane[i * 4 + 1] = normals[i][1];
        in.plane[i * 4 + 2] = normals[i][2];
        in.plane[i * 4 + 3] = 10.0f;
    }

    in.lowest[0] = -1.0f;
    in.lowest[1] = -1.0f;
    in.lowest[2] = -1.0f;
    in.highest[0] = 1.0f;
    in.highest[1] = 1.0f;
    in.highest[2] = 1.0f;

    // Единичный кадр с местом в нуле: строки по четыре слова, место на 0x30.
    in.frame[0] = 1.0f;
    in.frame[5] = 1.0f;
    in.frame[10] = 1.0f;
    in.frame[15] = 1.0f;
    in.with_frame = false;
    return in;
}

void PlaceBox(Inputs& in, float x, float y, float z, float half) {
    in.lowest[0] = x - half;
    in.lowest[1] = y - half;
    in.lowest[2] = z - half;
    in.highest[0] = x + half;
    in.highest[1] = y + half;
    in.highest[2] = z + half;
}

int BoxPlanesCase() {
    int bad = 0;
    unsigned label = 0;

    // Внутри, снаружи по каждой из шести сторон, и на каждой грани.
    {
        const float centres[7][3] = {
            {0.0f, 0.0f, 0.0f},  {40.0f, 0.0f, 0.0f}, {-40.0f, 0.0f, 0.0f},
            {0.0f, 40.0f, 0.0f}, {0.0f, -40.0f, 0.0f}, {0.0f, 0.0f, 40.0f},
            {0.0f, 0.0f, -40.0f},
        };
        const float halves[] = {0.5f, 1.0f, 9.0f, 9.5f, 10.0f, 11.0f, 100.0f};
        const unsigned half_count = sizeof(halves) / sizeof(halves[0]);

        for (unsigned c = 0; c < 7; ++c) {
            for (unsigned h = 0; h < half_count; ++h) {
                Inputs in = Base();
                PlaceBox(in, centres[c][0], centres[c][1], centres[c][2],
                         halves[h]);
                bad += RunOne("куб", label++, in);
            }
        }

        // Ровно на грани: центр коробки на самой плоскости.
        for (unsigned c = 1; c < 7; ++c) {
            Inputs in = Base();
            PlaceBox(in, centres[c][0] * 0.25f, centres[c][1] * 0.25f,
                     centres[c][2] * 0.25f, 1.0f);
            bad += RunOne("на грани", label++, in);
        }
    }

    // Вырожденные коробки и перевёрнутые углы.
    {
        Inputs in = Base();
        PlaceBox(in, 0.0f, 0.0f, 0.0f, 0.0f);
        bad += RunOne("точка в центре", label++, in);

        in = Base();
        PlaceBox(in, 30.0f, 0.0f, 0.0f, 0.0f);
        bad += RunOne("точка снаружи", label++, in);

        // Углы наоборот: полуразмер выходит отрицательным.
        in = Base();
        in.lowest[0] = 1.0f;  in.lowest[1] = 1.0f;  in.lowest[2] = 1.0f;
        in.highest[0] = -1.0f; in.highest[1] = -1.0f; in.highest[2] = -1.0f;
        bad += RunOne("углы наоборот", label++, in);

        in = Base();
        PlaceBox(in, 0.0f, 0.0f, 0.0f, kInf);
        bad += RunOne("бесконечная коробка", label++, in);

        in = Base();
        in.lowest[1] = kNaN;
        bad += RunOne("не-число в углу", label++, in);

        in = Base();
        in.plane[2] = kNaN;
        bad += RunOne("не-число в нормали", label++, in);

        in = Base();
        in.plane[7] = kNaN;
        bad += RunOne("не-число в постоянной", label++, in);

        in = Base();
        for (unsigned i = 0; i < 24; ++i) {
            in.plane[i] = 0.0f;
        }
        bad += RunOne("плоскости нулевые", label++, in);

        // Одна плоскость с отрицательной постоянной -- коробка снаружи по ней
        // одной, и ранний выход должен сработать на первом же витке.
        in = Base();
        in.plane[3] = -50.0f;
        bad += RunOne("первая плоскость далеко", label++, in);

        in = Base();
        in.plane[23] = -50.0f;
        bad += RunOne("последняя плоскость далеко", label++, in);
    }

    // Тот же набор через кадр: 0x006BE800 переписывает оба угла на месте, и
    // дальше читается уже перенесённая коробка.
    {
        const float frames[3][16] = {
            // Единичный, место в нуле.
            {1.0f, 0.0f, 0.0f, 0.0f,
             0.0f, 1.0f, 0.0f, 0.0f,
             0.0f, 0.0f, 1.0f, 0.0f,
             0.0f, 0.0f, 0.0f, 1.0f},
            // Поворот на неудобный угол и сдвиг долями.
            {0.8f, 0.6f, 0.0f, 0.0f,
             -0.6f, 0.8f, 0.0f, 0.0f,
             0.0f, 0.0f, 1.0f, 0.0f,
             0.35f, -0.7f, 0.1f, 1.0f},
            // Неравномерный масштаб с отрицательной осью.
            {2.5f, 0.0f, 0.0f, 0.0f,
             0.0f, -0.3f, 0.0f, 0.0f,
             0.0f, 0.0f, 1.7f, 0.0f,
             -3.3f, 4.7f, 0.9f, 1.0f},
        };

        const float centres[5][3] = {
            {0.0f, 0.0f, 0.0f},   {3.3f, -1.7f, 0.9f}, {12.0f, 0.0f, 0.0f},
            {-40.0f, 0.0f, 0.0f}, {0.0f, 7.7f, -7.7f},
        };
        const float halves[] = {0.35f, 1.0f, 4.4f, 12.0f};
        const unsigned half_count = sizeof(halves) / sizeof(halves[0]);

        for (unsigned f = 0; f < 3; ++f) {
            for (unsigned c = 0; c < 5; ++c) {
                for (unsigned h = 0; h < half_count; ++h) {
                    Inputs in = Base();
                    in.with_frame = true;
                    for (unsigned i = 0; i < 16; ++i) {
                        in.frame[i] = frames[f][i];
                    }
                    PlaceBox(in, centres[c][0], centres[c][1], centres[c][2],
                             halves[h]);
                    bad += RunOne("через кадр", label++, in);
                }
            }
        }

        Inputs in = Base();
        in.with_frame = true;
        in.frame[5] = kNaN;
        bad += RunOne("не-число в кадре", label++, in);
    }

    // Наклонные плоскости и доли: радиус и расстояние оригинал держит
    // широкими, и на удобных числах этого не слышно.
    {
        const float grid[] = {
            0.1f, 0.3f, 0.7f, 0.35f, 1.1f, 2.7f, 3.42f, 0.9999f,
        };
        const unsigned grid_count = sizeof(grid) / sizeof(grid[0]);

        for (unsigned g = 0; g < grid_count; ++g) {
            const float t = grid[g];

            Inputs in = Base();
            for (unsigned i = 0; i < 6; ++i) {
                in.plane[i * 4 + 0] += t * 0.13f;
                in.plane[i * 4 + 1] -= t * 0.29f;
                in.plane[i * 4 + 2] += t * 0.07f;
                in.plane[i * 4 + 3] = 10.0f - t;
            }
            PlaceBox(in, t, -t * 2.0f, t * 0.5f, t * 3.0f);
            bad += RunOne("доли: наклон", label++, in);

            in = Base();
            PlaceBox(in, 10.0f - t, 0.0f, 0.0f, t);
            bad += RunOne("доли: у самой грани", label++, in);

            in = Base();
            in.with_frame = true;
            in.frame[0] = t;
            in.frame[5] = t + 0.1f;
            in.frame[10] = t - 0.1f;
            in.frame[12] = t * 7.0f;
            in.frame[13] = -t * 3.0f;
            in.frame[14] = t;
            PlaceBox(in, t, t, t, t * 2.0f);
            bad += RunOne("доли: кадр", label++, in);
        }
    }

    // Особые значения по одному в нормаль, в постоянную и в угол.
    for (unsigned v = 0; v < kQuietValueCount; ++v) {
        const float value = kQuietValues[v];

        Inputs in = Base();
        in.plane[0] = value;
        bad += RunOne("особые: нормаль", label++, in);

        in = Base();
        in.plane[3] = value;
        bad += RunOne("особые: постоянная", label++, in);

        in = Base();
        in.lowest[0] = value;
        bad += RunOne("особые: нижний угол", label++, in);

        in = Base();
        in.highest[2] = value;
        bad += RunOne("особые: верхний угол", label++, in);
    }

    (void)kNegInf;
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006cf2b0, "ClassifyBoxAgainstPlanes", BoxPlanesCase);
