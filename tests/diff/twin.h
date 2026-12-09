#pragma once

// Общая оснастка разборов: пара одинаково залитых блоков и побайтное
// сравнение чисел, у которых равенство и совпадение — разные вещи.
//
// Заведена 4 сентября, когда стенд пошёл по математике файлами: `Twin`
// написана была для `fields.cpp`, а нужна каждому следующему разбору, где у
// подмены есть объект. Держать её копией в каждом файле значило бы чинить
// найденную в ней ошибку в шестидесяти местах — а ошибка там уже была: слот
// указателя у двух сторон разный по построению, и первое правило сравнения
// объявляло расхождением всякую законную перезапись такого слота.

#include <windows.h>

#include <stdio.h>
#include <string.h>

#include "case.h"

namespace nfs::diff {

inline float FromBits(unsigned bits) {
    float out;
    memcpy(&out, &bits, sizeof out);
    return out;
}

const float kNaN = FromBits(0x7fc00000u);
const float kSignallingNaN = FromBits(0x7f800001u);
const float kInf = FromBits(0x7f800000u);
const float kNegInf = FromBits(0xff800000u);
const float kNegZero = FromBits(0x80000000u);

// Набор входов, через который прогоняется всякое сравнение: оба нуля, обе
// бесконечности, тихий и сигнальный NaN и несколько обычных чисел по обе
// стороны от единицы. Держится здесь, а не в разборе: сравнение, прогнанное
// не через все шесть особых значений, отвечает не на тот вопрос.
const float kValues[] = {
    0.0f, kNegZero, 0.25f, 0.5f, 1.0f, 2.0f, -0.25f, -1.0f,
    kInf, kNegInf, kNaN, kSignallingNaN, 1e-30f, -1e-30f, 1e30f,
};
const unsigned kValueCount = sizeof(kValues) / sizeof(kValues[0]);

// Тот же набор без сигнального NaN, и берётся он не для послабления, а там,
// где вопрос теряет смысл: если в одну арифметическую цепочку приходят ДВА
// не-числа, ответ выбирает x87, и правило у него не одно. Для пары тихих
// побеждает то, у которого мантисса больше. Для пары «тихий и сигнальный» —
// и это наш случай — возвращается **исходный тихий** операнд, а сигнальный
// отбрасывается вместе со своей нагрузкой. То есть ответ зависит от того,
// какой из двух стои́т приёмником, а какой источником.
//
// Различить это можно только по байтам, и они здесь есть: у оригинала
// `fld [eax+0x10]; fmul [ecx+0x4]` держит поле матрицы приёмником, а у нас
// GCC собрал `fmuls 0x10(%eax)` при точке в `st(0)` — операнды переставлены
// местами. Переставлены не по нашему исходнику: в нём написано
// `At<float>(matrix, 0x20) * point[2]`, а собрано `p[2] * m[0x20]`.
// Закрепить порядок из C++ нечем — умножение и сложение для компилятора
// коммутативны, и никакая запись выражения этого не отменяет.
//
// Различие при этом ровно в нагрузке NaN, а не в значении: обе стороны
// отвечают «не число». Состояния «два разных NaN в одном выражении» игра не
// достигает — сигнальных NaN нет ни в файлах атрибутов, ни среди того, что
// производит сам сопроцессор, — и проект такой вопрос уже отклонял однажды:
// в `make polarity` исход «несравнимы» выброшен из ответов намеренно.
//
// Там, где не-число проходит через выражение ОДНО (зажим, сравнение, знак),
// сигнальный NaN спрашивает настоящее — маску ветвления — и остаётся в
// наборе. Именно им проверены все шестьдесят подмен `fields.cpp`.
const float kQuietValues[] = {
    0.0f, kNegZero, 0.25f, 0.5f, 1.0f, 2.0f, -0.25f, -1.0f,
    kInf, kNegInf, kNaN, 7.5f, 1e-30f, -1e-30f, 1e30f,
};
const unsigned kQuietValueCount =
    sizeof(kQuietValues) / sizeof(kQuietValues[0]);

// Открыть на запись кусок образа игры вне тех секций, что стенд переносит по
// rawSize. Глобали в bss читаются нулями — область под них загрузчик стенда
// отвёл, — но открыты они не обязательно: у `ArmTimedEvent` счётчик лежит по
// `0x00925AE8`, а сырых байт `.data` хватает лишь до `0x0090E000`.
inline bool MakeWritable(unsigned address, unsigned bytes) {
    unsigned long was = 0;
    return VirtualProtect(reinterpret_cast<void*>(address), bytes,
                          PAGE_EXECUTE_READWRITE, &was) != 0;
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Опорожнить стек сопроцессора, сохранив слово управления.
//
// Нужно там, где оригинал возвращается, не сняв своё значение. У i386 таких
// регистров восемь, и восьмой лишний вызов даёт «неопределённость» — тот самый
// `ffff c000 0000 0000 0000`, — после чего врут все разборы подряд, а не тот,
// что переполнил. Первым это показал `0x005C8E70`: его сингулярный выход
// (`je 0x5C92B4` с 0x005C8E98) перепрыгивает через четыре `fstp st(0)` и
// уносит определитель с собой. Повторять такую утечку у себя незачем — она не
// наблюдаема ничем, кроме глубины стека, — а вот считать после неё нельзя.
//
// `fninit` заодно ставит слово управления по умолчанию, поэтому оно снимается
// и возвращается на место: точность вычислений — часть того, что сверяется.
inline void ResetCoprocessor() {
    unsigned short control = 0;
    __asm__ volatile("fnstcw %0" : "=m"(control));
    __asm__ volatile("fninit");
    __asm__ volatile("fldcw %0" : : "m"(control));
}

// Пара одинаково залитых блоков. Всё, чего подмена не написала, останется
// заливкой у обеих сторон и сравняется; лишняя запись разойдётся.
//
// Заливка не нулевая нарочно: ноль — законное значение поля, и запись нуля
// туда, куда писать не следовало, на нулевом фоне невидима.
template <unsigned Size>
class Twin {
public:
    Twin() { Fill(0xcd); }

    void Fill(unsigned char pattern) {
        memset(ours_, pattern, Size);
        memset(theirs_, pattern, Size);
        planted_ = 0;
    }

    void* Ours() { return ours_; }
    void* Theirs() { return theirs_; }

    void Seed(unsigned offset, float value) {
        memcpy(ours_ + offset, &value, sizeof value);
        memcpy(theirs_ + offset, &value, sizeof value);
    }
    void SeedWord(unsigned offset, unsigned value) {
        memcpy(ours_ + offset, &value, sizeof value);
        memcpy(theirs_ + offset, &value, sizeof value);
    }
    void SeedShort(unsigned offset, short value) {
        memcpy(ours_ + offset, &value, sizeof value);
        memcpy(theirs_ + offset, &value, sizeof value);
    }
    void SeedByte(unsigned offset, unsigned char value) {
        ours_[offset] = value;
        theirs_[offset] = value;
    }

    // Положить в слот указатель на соответствующий блок другой пары. Слот
    // запоминается: перед сравнением он будет проверен и выровнен.
    template <unsigned Other>
    void SeedPointer(unsigned offset, Twin<Other>& target,
                     unsigned targetOffset = 0) {
        void* const ours = static_cast<char*>(target.Ours()) + targetOffset;
        void* const theirs = static_cast<char*>(target.Theirs()) + targetOffset;
        memcpy(ours_ + offset, &ours, sizeof ours);
        memcpy(theirs_ + offset, &theirs, sizeof theirs);
        Plant(offset, ours, theirs);
    }

    // Объявить слот указательным, ничего в него не кладя. Нужно там, где
    // указатель внутрь арены пишет сама подмена: у двух сторон он по
    // построению разный, и побайтно такой слот не сходится никогда.
    void WatchPointer(unsigned offset) {
        void* current = nullptr;
        memcpy(&current, ours_ + offset, sizeof current);
        void* mine = nullptr;
        memcpy(&mine, theirs_ + offset, sizeof mine);
        Plant(offset, current, mine);
    }

    void SeedNull(unsigned offset) {
        void* const nothing = nullptr;
        memcpy(ours_ + offset, &nothing, sizeof nothing);
        memcpy(theirs_ + offset, &nothing, sizeof nothing);
    }

    int Compare(const char* what) {
        int bad = 0;
        for (unsigned index = 0; index < planted_; ++index) {
            void* ours = nullptr;
            void* theirs = nullptr;
            memcpy(&ours, ours_ + slot_[index], sizeof ours);
            memcpy(&theirs, theirs_ + slot_[index], sizeof theirs);
            // Переписать слот функция вправе — `AdvanceTableCursor` роняет
            // курсор именно так, — и расхождением это становится, только если
            // стороны разошлись: одна оставила посаженное, другая нет, либо
            // обе написали туда разное.
            const bool oursKept = ours == plantedOurs_[index];
            const bool theirsKept = theirs == plantedTheirs_[index];
            // Написанное сторонами сходится тремя способами, и все три значат
            // одно: слот указывает на одно и то же место своей арены. Ровно то
            // же значение — это указатель наружу обеих. Одинаковое смещение от
            // начала своего блока — указатель внутрь этой пары, и его адреса у
            // двух сторон разные по построению. Одинаковый сдвиг от посаженного
            // — курсор, который обе стороны продвинули на столько же.
            char* const here = reinterpret_cast<char*>(ours_);
            char* const there = reinterpret_cast<char*>(theirs_);
            char* const oursByte = static_cast<char*>(ours);
            char* const theirsByte = static_cast<char*>(theirs);
            const bool sameHere =
                oursByte >= here && oursByte < here + Size &&
                theirsByte >= there && theirsByte < there + Size &&
                (oursByte - here) == (theirsByte - there);
            const bool sameStep =
                plantedOurs_[index] != nullptr &&
                (static_cast<char*>(ours) -
                 static_cast<char*>(plantedOurs_[index])) ==
                    (static_cast<char*>(theirs) -
                     static_cast<char*>(plantedTheirs_[index]));
            const bool agree = ours == theirs || sameHere || sameStep;
            if (oursKept != theirsKept || (!oursKept && !agree)) {
                printf("    %s: слот указателя +0x%02x — оригинал %s, наша %s\n",
                       what, slot_[index],
                       theirsKept ? "оставил посаженное" : "переписал",
                       oursKept ? "оставила посаженное" : "переписала");
                ++bad;
            }
            // Выровнять и у той, и у другой стороны: дальше сравниваются байты,
            // а планированный указатель у двух сторон разный по построению.
            memset(ours_ + slot_[index], 0, sizeof(void*));
            memset(theirs_ + slot_[index], 0, sizeof(void*));
        }
        return bad + ::nfs::diff::CompareWords(what, ours_, theirs_, Size);
    }

private:
    void Plant(unsigned offset, void* ours, void* theirs) {
        if (planted_ >= kSlots) { __builtin_trap(); }
        slot_[planted_] = offset;
        plantedOurs_[planted_] = ours;
        plantedTheirs_[planted_] = theirs;
        ++planted_;
    }

    static const unsigned kSlots = 48;

    unsigned char ours_[Size];
    unsigned char theirs_[Size];
    unsigned slot_[kSlots];
    void* plantedOurs_[kSlots];
    void* plantedTheirs_[kSlots];
    unsigned planted_ = 0;
};

inline int CompareOne(const char* what, unsigned index, float ours, float theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareFloats(label, &ours, &theirs, 1);
}


// Ответ, который оригинал оставляет в st(0) неокруглённым, сузив до `float`
// проверить нельзя: сужение округляет нашу сторону ровно так же, как её
// округлил бы GCC, и гасит именно то расхождение, ради которого спрашивают.
// Значащих байт у `long double` на i386 десять; остальные два — набивка.
inline int CompareWideOne(const char* what, unsigned index, long double ours,
                          long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &ours, &theirs, 10);
}

// То же для целого и для ответа «да/нет»: у обоих сравнивается запись, а не
// значение — `bool` оригинала приходит в `al`, и старшие биты нас не касаются.
inline int CompareInt(const char* what, unsigned index, int ours, int theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &ours, &theirs, sizeof ours);
}

inline int CompareBool(const char* what, unsigned index, bool ours, bool theirs) {
    const unsigned char left = ours ? 1u : 0u;
    const unsigned char right = theirs ? 1u : 0u;
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &left, &right, 1);
}

}  // namespace nfs::diff
