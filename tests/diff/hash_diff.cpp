#include <stdio.h>

#include "case.h"
#include "core/original.h"

// Разбор обеих инстанциаций строкового 64-битного хеша. Обе только считают:
// читают строку, зовут свой буферный хеш внутри образа и возвращают пару
// регистров — ни игрового состояния, ни импортов на пути нет.
//
// Проверять здесь стоит именно данные, а не форму: длина считается нашим
// циклом, а оригинал сканирует строку своим, и ответ буферного хеша зависит
// от длины побайтно. Пустая строка и ноль — отдельные ветки: оригинал на них
// чистит eax и edx по отдельности, то есть отвечает нулём, а не хешем нуля.

namespace nfs::hash {
unsigned long long Hash64String(const char* text);
unsigned long long Hash64String_5ccb90(const char* text);
}  // namespace nfs::hash

namespace {

using Fn = unsigned long long(const char*);

const char* const kTexts[] = {
    "",
    "a",
    "ab",
    "abc",
    "abcd",
    "abcde",
    "abcdefg",
    "abcdefgh",
    "abcdefghijk",
    "gameplay",
    "FE_Career",
    "pursuit_level_settings",
    "\x80\xff\x01\x7f",
    "The quick brown fox jumps over the lazy dog, twice over, and once more.",
};

int RunPair(const char* label, Fn* ours, Fn* theirs) {
    int bad = 0;
    for (unsigned i = 0; i < sizeof(kTexts) / sizeof(kTexts[0]); ++i) {
        const unsigned long long a = ours(kTexts[i]);
        const unsigned long long b = theirs(kTexts[i]);
        char what[96];
        snprintf(what, sizeof(what), "%s[%u] \"%.24s\"", label, i, kTexts[i]);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    }
    // Нулевой указатель: обе стороны обязаны выйти на ту же ветку.
    const unsigned long long a = ours(nullptr);
    const unsigned long long b = theirs(nullptr);
    char what[96];
    snprintf(what, sizeof(what), "%s[null]", label);
    bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    return bad;
}

int Hash64StringCase() {
    return RunPair("hash64", nfs::hash::Hash64String,
                   nfs::OriginalAt<Fn>(0x004522f0));
}

int Hash64String5ccb90Case() {
    return RunPair("hash64.5ccb90", nfs::hash::Hash64String_5ccb90,
                   nfs::OriginalAt<Fn>(0x005ccb90));
}

}  // namespace

NFS_DIFF_CASE(0x004522f0, "Hash64String", Hash64StringCase);
NFS_DIFF_CASE(0x005ccb90, "Hash64String_5ccb90", Hash64String5ccb90Case);
