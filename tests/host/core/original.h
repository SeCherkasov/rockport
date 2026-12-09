#pragma once

// Подставка вместо src/core/original.h для хостовой сборки тестов.
//
// Настоящий заголовок объявляет соглашения о вызовах 32-битной x86 и
// приводит адрес внутри speed.exe к указателю на функцию. Ни то, ни другое
// не имеет смысла на 64-битном хосте: __attribute__((thiscall)) там
// игнорируется с предупреждением, а адрес не помещается в указатель.
//
// Тест подключает этот файл раньше настоящего за счёт -Itests/host перед
// -Isrc. Сам src/ при этом не трогается: подмены собираются с настоящим
// заголовком, как и раньше.

#include <cstdlib>
#include <type_traits>

#define NFS_THISCALL
#define NFS_STDCALL
#define NFS_FASTCALL
#define NFS_REGPARM3

// Адрес данных оригинала -- само число, как в стенде make diff.
#define NFS_DATA(address) (address)

// Пункты 3-4: адрес объекта копии и его поле, те же не-selfboot ветки, что
// в настоящем заголовке. Константы адресов лежат в selfboot/data/*/objects.h
// и на хосте работают как числа; объект копии целиком (NFS_OBJ) хостовой
// тест не читает -- определений копии в хостовой сборке нет.
#define NFS_AT(object, ...) \
    NFS_DATA(::nfs::copy::at::object __VA_OPT__(+(__VA_ARGS__)))
#define NFS_AT_INT(object, ...) \
    NFS_DATA(static_cast<int>(::nfs::copy::at::object __VA_OPT__(+(__VA_ARGS__))))
#define NFS_OBJ(object, ...) (::nfs::copy::object __VA_ARGS__)

namespace nfs {

using Address = unsigned long;

namespace detail {

// Сколько раз тест ушёл в оригинал. Дерево делает это только двумя путями —
// «map/set<T> too long» и «invalid map/set<T> iterator», — и оба обязаны
// молчать: проверка, которая их разбудила, ничего не доказывает.
inline int g_original_calls = 0;

template <typename Signature>
struct Trap;

template <typename Result, typename... Args>
struct Trap<Result(Args...)> {
    static Result Call(Args...) {
        ++g_original_calls;
        if constexpr (!std::is_void_v<Result>) {
            return Result{};
        }
    }
};

}  // namespace detail

template <typename Signature>
inline Signature* OriginalAt(Address) {
    return &detail::Trap<Signature>::Call;
}

// CodeAt в модуле зовёт то, что стоит по адресу сейчас (наша подмена, правка
// соседнего плагина или оригинал). На хосте по адресу нет ничего, и вызов
// считается тем же уходом наружу, что и OriginalAt.
template <typename Signature>
inline Signature* CodeAt(Address) {
    return &detail::Trap<Signature>::Call;
}

// Вызов по имени (пункт 2): тело -- наша собственная подмена, и на хосте
// оно недоступно точно так же, как и образ. Аргумент отбрасывается: адрес
// тела игре не нужен, а тест не тянет за собой её объектники. Чтобы
// отброшенный адрес не остался в объектнике теста (сборка без оптимизации),
// дерево требует определения -- оно лежит в tree_test.cpp и никогда не
// исполняется.
template <typename Signature>
inline Signature* Named(Signature* body) {
    (void)body;
    return &detail::Trap<Signature>::Call;
}

}  // namespace nfs
