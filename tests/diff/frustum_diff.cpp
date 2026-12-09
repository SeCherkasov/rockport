// Разбор 0x006C8CD0 -- построение фрустума из матрицы 4x4.
//
// Тело берёт шестнадцать слов матрицы и заполняет объект целиком: шесть
// нормализованных плоскостей по +0x00..+0x5F, шесть слов знаков по +0x60 и
// восемь угловых точек по три слова с +0x78, то есть 0xD8 байт. Наружу оно
// уходит один раз -- в 0x006C88D0, пересечение трёх плоскостей, -- и та живёт
// внутри образа и пишет только в тот угол, что ей дали. Игрового состояния не
// трогает ни одна из двух, поэтому стенд её берёт целиком.
//
// Сверяется весь блок побайтно, а не по значению: у плоскости, чья нормаль
// нулевая, деление на длину даёт бесконечность, и такой ответ обязан совпасть
// битами, а не «оба не числа».
//
// Наборы. Проекция с обычными параметрами проверяет рабочий путь. Проекция,
// собранная из неудобных десятичных долей, проверяет двадцать четыре округления
// на входе и четыре на каждой нормализации: на точных двоичных значениях
// разницы между широким и узким не слышно по построению. Вырожденные матрицы
// (нулевая, с нулевым столбцом) проверяют, что делает деление на нулевую длину
// и куда после этого уходит пересечение трёх плоскостей. Особые значения --
// не-число и бесконечность по одному слову -- проверяют шесть сравнений знака:
// маска у оригинала `test ah,0x5` с `jp` через запись, то есть несравнимое
// расстояние бит не ставит, ровно как `< 0.0f` в C++.

#include <cstdio>
#include <cstring>

#include "core/original.h"
#include "twin.h"

namespace nfs::render {
void* NFS_THISCALL BuildFrustumFromMatrix_6c8cd0(void* self, const void* matrix);
}  // namespace nfs::render

namespace {

using ::nfs::diff::CompareWords;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;

using BuildFn = void* NFS_THISCALL(void*, const void*);

// 0xD8 байт заполняет само тело; хвост держится ради того, чтобы запись за
// объявленный конец было видно как расхождение, а не как порчу стека.
const unsigned kFilled = 0xd8;

struct Rig {
    unsigned char block[0x100];
};

int RunOne(const char* what, unsigned index, const float* matrix) {
    BuildFn* const original = reinterpret_cast<BuildFn*>(0x006c8cd0);

    Rig mine;
    Rig theirs;
    memset(&mine, 0xcd, sizeof mine);
    memset(&theirs, 0xcd, sizeof theirs);

    float copy_ours[16];
    float copy_theirs[16];
    memcpy(copy_ours, matrix, sizeof copy_ours);
    memcpy(copy_theirs, matrix, sizeof copy_theirs);

    ::nfs::diff::ResetCoprocessor();
    void* const ours_answer =
        ::nfs::render::BuildFrustumFromMatrix_6c8cd0(mine.block, copy_ours);
    ::nfs::diff::ResetCoprocessor();
    void* const theirs_answer = original(theirs.block, copy_theirs);

    char label[128];
    snprintf(label, sizeof label, "%s #%u", what, index);

    int bad = CompareWords(label, mine.block, theirs.block, sizeof mine.block);

    // Ответ -- сам объект, и обе стороны обязаны отдать свой.
    const bool ours_is_self = ours_answer == mine.block;
    const bool theirs_is_self = theirs_answer == theirs.block;
    char answer_label[160];
    snprintf(answer_label, sizeof answer_label, "%s #%u: ответ", what, index);
    bad += CompareWords(answer_label, &ours_is_self, &theirs_is_self,
                        sizeof ours_is_self);

    // Матрицу тело только читает.
    char source_label[160];
    snprintf(source_label, sizeof source_label, "%s #%u: матрица", what, index);
    bad += CompareWords(source_label, copy_ours, copy_theirs, sizeof copy_ours);
    return bad;
}

// Перспективная проекция в том виде, в каком её кладёт D3D: строки по четыре
// слова, глубина в третьем столбце.
void Perspective(float* m, float width, float height, float near_plane,
                 float far_plane) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = width;
    m[5] = height;
    m[10] = far_plane / (far_plane - near_plane);
    m[11] = 1.0f;
    m[14] = -near_plane * far_plane / (far_plane - near_plane);
}

int FrustumCase() {
    int bad = 0;
    unsigned label = 0;

    // Единичная матрица: плоскости выходят осевыми, длины единичные.
    {
        float m[16];
        memset(m, 0, sizeof m);
        m[0] = 1.0f;
        m[5] = 1.0f;
        m[10] = 1.0f;
        m[15] = 1.0f;
        bad += RunOne("BuildFrustum единичная", label++, m);
    }

    // Рабочие проекции: узкая и широкая, ближняя плоскость близко и далеко.
    {
        const float sets[4][4] = {
            {1.7320508f, 2.4142137f, 0.1f, 1000.0f},
            {1.0f, 1.7777778f, 1.0f, 500.0f},
            {2.4142137f, 2.4142137f, 0.05f, 12000.0f},
            {0.75f, 1.3333334f, 2.5f, 80.0f},
        };
        for (unsigned i = 0; i < 4; ++i) {
            float m[16];
            Perspective(m, sets[i][0], sets[i][1], sets[i][2], sets[i][3]);
            bad += RunOne("BuildFrustum проекция", label++, m);
        }
    }

    // Проекция с поворотом: все шестнадцать слов заняты, и ни одно не является
    // точным двоичным значением. Округления слышно только здесь.
    {
        float m[16] = {
            0.3170f,  -0.7130f, 0.6271f, 0.6270f,
            0.9013f,  0.4173f,  0.1131f, 0.1130f,
            -0.2951f, 0.5631f,  0.7713f, 0.7710f,
            13.7031f, -4.1173f, 91.3317f, 91.3510f,
        };
        bad += RunOne("BuildFrustum доли", label++, m);

        // Тот же поворот, сдвинутый на один младший разряд по каждому месту:
        // два произведения почти равны, и их разность выносит бит наверх.
        for (unsigned i = 0; i < 16; ++i) {
            m[i] = m[i] * 1.0000001f;
        }
        bad += RunOne("BuildFrustum доли сдвинутые", label++, m);
    }

    // Вырожденные: нулевая матрица и матрица с нулевой глубиной. Длина нормали
    // обращается в ноль, и деление 1.0f на неё -- это то, что оригинал делает
    // без сторожа (`fdivr DWORD PTR ds:0x89096C` на 0x006C8F55).
    {
        float m[16];
        memset(m, 0, sizeof m);
        bad += RunOne("BuildFrustum нулевая", label++, m);

        Perspective(m, 1.7320508f, 2.4142137f, 0.1f, 1000.0f);
        m[10] = 0.0f;
        m[11] = 0.0f;
        m[14] = 0.0f;
        bad += RunOne("BuildFrustum без глубины", label++, m);
    }

    // Особые значения по одному слову: они решают, куда уходит несравнимое в
    // шести проверках знака и в пересечении трёх плоскостей.
    {
        const float specials[5] = {kNaN, kInf, kNegInf, kNegZero, -0.0f};
        for (unsigned s = 0; s < 5; ++s) {
            for (unsigned place = 0; place < 16; place += 5) {
                float m[16];
                Perspective(m, 1.7320508f, 2.4142137f, 0.1f, 1000.0f);
                m[place] = specials[s];
                bad += RunOne("BuildFrustum особое", label++, m);
            }
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006c8cd0, "BuildFrustumFromMatrix", FrustumCase);
