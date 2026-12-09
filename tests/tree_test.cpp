// Проверяет шаблон красно-чёрного дерева из src/game/stl/trees/tree.h.
//
// Этот тест появился потому, что сверить удаление по дизассемблеру нельзя.
// Все остальные подмены сверяются инструкция за инструкцией с оригиналом, но
// GCC разворачивает оба поворота внутрь Erase, и на 249 инструкций оригинала
// приходится 430 наших. Разница в них — это разница в раскладке, а не в
// поведении, и глазами она не читается.
//
// Зато само дерево — обычный C++: игровой памяти в нём нет, из окружения ему
// нужны только Allocate/Free/TooLong из своего же traits. Значит, его можно
// собрать на хосте и проверить не текст, а поведение: после каждой операции
// дерево обязано остаться красно-чёрным, отсортированным и того же размера,
// что и std::map, которым мы за ним следим.
//
// Что именно ловится здесь и не ловится больше нигде:
//   * перекраска при замене узла преемником — цвета МЕНЯЮТСЯ местами, и
//     перебалансировка смотрит на цвет, оказавшийся на месте удаляемого;
//   * head->left и head->right правятся только в ветке «не более одного
//     потомка»; «услужливая» правка в обеих ломает begin();
//   * случай 3 перебалансировки поворачивает в ПРОТИВОПОЛОЖНУЮ сторону;
//   * размер, с которым узел возвращается аллокатору: FastMem_Free считает
//     номер списка по переданному размеру, а не по заголовку блока.
//
// Чего этот тест не доказывает — стоит держать в голове. Он показывает, что
// перед нами исправное красно-чёрное дерево, а не что перед нами ТО САМОЕ
// дерево из speed.exe. Совпадение с оригиналом обеспечивается переписыванием
// по дизассемблеру, а не отсюда: реализация с другой раскладкой узлов или с
// другим порядком перекраски прошла бы эти проверки так же. Зато обратное
// верно жёстко — переписанное с ошибкой дерево их не проходит.
//
// Проверено мутациями: обмен цветов при замене преемником, направление
// поворота в третьем случае перебалансировки, перебалансировка без проверки
// цвета удалённого, вычисление преемника после отцепки узла, красный часовой
// и освобождение узла размером значения — каждая из шести ломает тест. А вот
// правка head->left/head->right в обеих ветках Erase его не ломает, и не
// должна: узел с двумя потомками не бывает ни наименьшим, ни наибольшим.

#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

#include "game/stl/trees/tree.h"

// Host stand-ins for game diagnostics. The test checks that neither was called.
namespace nfs::memory {
int ReleasePrintf(const char*, ...) {
    ++nfs::detail::g_original_calls;
    return 0;
}
}

namespace nfs::platform {
void BreakIntoDebugger() { ++nfs::detail::g_original_calls; }
}

namespace {

int g_failures = 0;

void Fail(const char* what, const char* detail = nullptr) {
    if (detail != nullptr) {
        printf("  ПРОВАЛ  %s: %s\n", what, detail);
    } else {
        printf("  ПРОВАЛ  %s\n", what);
    }
    ++g_failures;
    // Сломанное дерево ломается на каждой следующей операции, и без этого
    // порога первая же настоящая ошибка даёт сотню тысяч строк, в которых
    // не видно ни первой, ни того, чем всё кончилось.
    if (g_failures >= 20) {
        puts("\nдальше не проверяем: дерево уже не дерево");
        std::exit(1);
    }
}

// Traits хостовой инстанциации. Значение — те же восемь байт, что у кэша
// образов кусков: ключ и одно поле следом, чтобы было видно, что вместе с
// узлом переезжает всё значение, а не один ключ.
struct HostTraits {
    struct Value {
        unsigned key;
        unsigned payload;
    };

    static inline int live = 0;      // сколько узлов сейчас выдано
    static inline int wrong_size = 0;  // сколько раз освободили не тем размером

    static void* Allocate(unsigned size) {
        ++live;
        return std::malloc(size);
    }

    static void Free(void* block, unsigned size) {
        if (size != sizeof(nfs::stl::TreeNode<Value>)) {
            ++wrong_size;
        }
        --live;
        std::free(block);
    }

    // Значение здесь — два слова, освобождать в нём нечего: у таких traits
    // крючок пуст, и вызов из Erase не даёт ни одной инструкции. Считаем
    // заходы, чтобы было видно, что он стои́т до освобождения самого узла.
    static inline int destroyed = 0;
    static void Destroy(Value*) { ++destroyed; }

    static void TooLong() { nfs::stl::ReportTooLong(); }
};

using Value = HostTraits::Value;
using Node = nfs::stl::TreeNode<Value>;
using TreeT = nfs::stl::Tree<Value>;
using Insertion = nfs::stl::InsertResult<Value>;
using Reference = std::map<unsigned, unsigned>;

constexpr unsigned char kRed = nfs::stl::kRed;
constexpr unsigned char kBlack = nfs::stl::kBlack;

// Обход поддерева: собирает ключи по возрастанию и по дороге проверяет всё,
// что должно быть верно в каждом узле.
void WalkSubtree(const Node* node, int blacks, int* black_height,
                 std::vector<Value>* keys) {
    if (node->is_nil != 0) {
        if (*black_height < 0) {
            *black_height = blacks;
        } else if (*black_height != blacks) {
            Fail("чёрная высота различается по путям");
        }
        return;
    }

    if (node->color == kBlack) {
        ++blacks;
    } else if (node->left->color == kRed || node->right->color == kRed) {
        Fail("красный узел с красным потомком");
    }

    if (node->left->is_nil == 0 && node->left->parent != node) {
        Fail("левый потомок смотрит не на своего родителя");
    }
    if (node->right->is_nil == 0 && node->right->parent != node) {
        Fail("правый потомок смотрит не на своего родителя");
    }

    WalkSubtree(node->left, blacks, black_height, keys);
    keys->push_back(node->value);
    WalkSubtree(node->right, blacks, black_height, keys);
}

// Полная проверка дерева против эталона. Гоняется после каждой операции.
void Validate(const char* what, TreeT* tree, const Reference& ref) {
    const Node* const head = tree->head;
    if (head->is_nil != 1) {
        Fail(what, "часовой перестал быть часовым");
        return;
    }
    if (head->color != kBlack) {
        // На этом держится вся перебалансировка: подъём вверх останавливается
        // на корне только потому, что родитель корня — часовой, а он чёрный.
        Fail(what, "часовой покрасился в красный");
    }

    Node* const root = head->parent;
    if (ref.empty()) {
        if (root != head || head->left != head || head->right != head) {
            Fail(what, "пустое дерево не замкнуто на часового");
        }
    } else if (root->parent != head) {
        Fail(what, "корень смотрит не на часового");
    } else if (root->color != kBlack) {
        Fail(what, "корень не чёрный");
    }

    int black_height = -1;
    std::vector<Value> seen;
    WalkSubtree(root, 0, &black_height, &seen);

    if (seen.size() != ref.size() || tree->size != ref.size()) {
        Fail(what, "размер разошёлся с эталоном");
        return;
    }

    std::size_t index = 0;
    for (const auto& entry : ref) {
        if (seen[index].key != entry.first || seen[index].payload != entry.second) {
            Fail(what, "порядок или значение разошлись с эталоном");
            return;
        }
        ++index;
    }

    if (ref.empty()) {
        return;
    }

    if (head->left != nfs::stl::Min<HostTraits>(root) ||
        head->left->value.key != ref.begin()->first) {
        Fail(what, "head->left — не минимум");
    }
    if (head->right != nfs::stl::Max<HostTraits>(root) ||
        head->right->value.key != ref.rbegin()->first) {
        Fail(what, "head->right — не максимум");
    }

    // Тот же самый обход, но через ++iterator: Inc обязан дать тот же порядок
    // и обязан остановиться ровно на часовом.
    index = 0;
    for (Node* it = tree->head->left; it != tree->head; nfs::stl::Inc<HostTraits>(&it)) {
        if (index >= seen.size() || it->value.key != seen[index].key) {
            Fail(what, "++iterator даёт не тот порядок");
            return;
        }
        ++index;
    }
    if (index != seen.size()) {
        Fail(what, "++iterator не дошёл до конца");
    }
}

// Вставка через ту же точку входа, которой пользуется игра.
bool InsertKey(TreeT* tree, Reference* ref, unsigned key, unsigned payload) {
    const Value value{key, payload};
    Insertion result{};
    nfs::stl::TreeInsertUnique<HostTraits>(tree, &result, &value);

    const bool expected = ref->find(key) == ref->end();
    if (result.inserted != expected) {
        Fail("вставка", expected ? "существующий ключ вытеснил новый"
                                 : "дубликат прошёл как новый ключ");
    }
    if (result.node == nullptr || result.node->value.key != key) {
        Fail("вставка", "вернулся не тот узел");
    }
    if (expected) {
        (*ref)[key] = payload;
    } else if (result.node->value.payload != (*ref)[key]) {
        Fail("вставка", "дубликат переписал значение");
    }
    return expected;
}

Node* FindKey(TreeT* tree, unsigned key) {
    Node* found = nullptr;
    nfs::stl::Find<HostTraits>(tree, &found, &key);
    return found;
}

// Удаление одного ключа с проверкой возвращаемого значения: erase обязан
// вернуть преемника удалённого, а для наибольшего ключа — end().
void EraseKey(TreeT* tree, Reference* ref, unsigned key) {
    Node* const node = FindKey(tree, key);
    const auto at = ref->find(key);

    if ((node == tree->head) != (at == ref->end())) {
        Fail("удаление", "find разошёлся с эталоном");
        return;
    }
    if (node == tree->head) {
        return;  // end() в Erase не передаём: оригинал на этом бросает
    }

    auto next = at;
    ++next;
    const bool next_is_end = next == ref->end();
    const unsigned next_key = next_is_end ? 0 : next->first;

    Node* returned = nullptr;
    nfs::stl::Erase<HostTraits>(tree, &returned, node);
    ref->erase(at);

    if (next_is_end) {
        if (returned != tree->head) {
            Fail("удаление", "после наибольшего ключа вернулся не end()");
        }
    } else if (returned == tree->head || returned->value.key != next_key) {
        Fail("удаление", "вернулся не преемник");
    }
}

// Шаг за шагом от begin() — так тест добирается до узла по его номеру, не
// заглядывая внутрь дерева.
Node* NodeAt(TreeT* tree, std::size_t index) {
    Node* it = tree->head->left;
    for (std::size_t i = 0; i < index; ++i) {
        nfs::stl::Inc<HostTraits>(&it);
    }
    return it;
}

unsigned g_random = 0x13572468u;

unsigned Next(unsigned bound) {
    g_random = g_random * 1664525u + 1013904223u;
    return (g_random >> 8) % bound;
}

void CheckBalance(const char* what) {
    if (HostTraits::live != 0) {
        printf("  ПРОВАЛ  %s: осталось выдано узлов: %d\n", what, HostTraits::live);
        ++g_failures;
    }
    if (HostTraits::wrong_size != 0) {
        printf("  ПРОВАЛ  %s: освобождений не тем размером: %d\n",
               what, HostTraits::wrong_size);
        ++g_failures;
        HostTraits::wrong_size = 0;
    }
}

// Вставка по возрастанию, по убыванию и вперемешку. Первые два — те самые
// вырожденные случаи, на которых перебалансировка вставки работает больше
// всего.
void TestInsertOrders() {
    puts("-- вставка: по возрастанию, по убыванию, вперемешку --");
    const int kCount = 200;

    for (int order = 0; order < 3; ++order) {
        TreeT tree{};
        nfs::stl::ConstructDefault<HostTraits>(&tree);
        Reference ref;
        // Пустое дерево проверяется до первой вставки не для порядка: цвет
        // часового больше нигде не виден. Подъём после вставки не сверяется с
        // корнем вовсе — он останавливается только потому, что родитель корня
        // часовой, а часовой чёрный. Стоит часовому покраснеть, и первая же
        // тройка узлов перекрасит его обратно (дядя корня — это он), успев
        // один раз перекрасить неправильно. Увидеть это можно только здесь.
        Validate("пустое дерево", &tree, ref);

        for (int i = 0; i < kCount; ++i) {
            unsigned key = 0;
            if (order == 0) {
                key = static_cast<unsigned>(i);
            } else if (order == 1) {
                key = static_cast<unsigned>(kCount - i);
            } else {
                key = Next(kCount * 4);
            }
            InsertKey(&tree, &ref, key, key * 7 + 1);
            Validate("вставка", &tree, ref);
        }

        // Каждый ключ обязан находиться, и ни одного лишнего.
        for (unsigned key = 0; key < static_cast<unsigned>(kCount) * 4; ++key) {
            Node* const found = FindKey(&tree, key);
            const bool present = ref.find(key) != ref.end();
            if (present != (found != tree.head)) {
                Fail("поиск", "разошёлся с эталоном");
                break;
            }
            if (present && found->value.payload != ref[key]) {
                Fail("поиск", "нашёл не то значение");
                break;
            }
        }

        nfs::stl::Tidy<HostTraits>(&tree);
        CheckBalance("вставка");
    }
}

// Удаление в трёх порядках. Удаление наименьшего и наибольшего гоняет правку
// head->left и head->right, случайное — обе ветки замены преемником.
void TestEraseOrders() {
    puts("-- удаление: с начала, с конца, случайно --");
    const int kCount = 200;

    for (int order = 0; order < 3; ++order) {
        TreeT tree{};
        nfs::stl::ConstructDefault<HostTraits>(&tree);
        Reference ref;
        // Пустое дерево проверяется до первой вставки не для порядка: цвет
        // часового больше нигде не виден. Подъём после вставки не сверяется с
        // корнем вовсе — он останавливается только потому, что родитель корня
        // часовой, а часовой чёрный. Стоит часовому покраснеть, и первая же
        // тройка узлов перекрасит его обратно (дядя корня — это он), успев
        // один раз перекрасить неправильно. Увидеть это можно только здесь.
        Validate("пустое дерево", &tree, ref);

        for (int i = 0; i < kCount; ++i) {
            const unsigned key = Next(kCount * 4);
            InsertKey(&tree, &ref, key, key * 3 + 2);
        }
        Validate("удаление: исходное дерево", &tree, ref);

        while (!ref.empty()) {
            unsigned key = 0;
            if (order == 0) {
                key = ref.begin()->first;
            } else if (order == 1) {
                key = ref.rbegin()->first;
            } else {
                auto at = ref.begin();
                std::advance(at, Next(static_cast<unsigned>(ref.size())));
                key = at->first;
            }
            EraseKey(&tree, &ref, key);
            Validate("удаление", &tree, ref);
        }

        nfs::stl::Tidy<HostTraits>(&tree);
        CheckBalance("удаление");
    }
}

// Вперемешку: вставки и удаления вперемешку на одном дереве, включая
// удаление отсутствующего ключа, которое обязано ничего не сделать.
void TestMixed() {
    puts("-- вставки и удаления вперемешку --");
    TreeT tree{};
    nfs::stl::ConstructDefault<HostTraits>(&tree);
    Reference ref;
    Validate("пустое дерево", &tree, ref);

    for (int step = 0; step < 4000; ++step) {
        const unsigned key = Next(120);
        if (Next(2) == 0) {
            InsertKey(&tree, &ref, key, key * 11 + 5);
        } else {
            EraseKey(&tree, &ref, key);
        }
        Validate("вперемешку", &tree, ref);
    }

    nfs::stl::Tidy<HostTraits>(&tree);
    CheckBalance("вперемешку");
}

// erase(first, last) — и в общем виде, и по короткому пути «весь диапазон»,
// который не перебалансирует ничего, а выбрасывает дерево целиком.
void TestEraseRange() {
    puts("-- erase(first, last) --");

    for (int round = 0; round < 40; ++round) {
        TreeT tree{};
        nfs::stl::ConstructDefault<HostTraits>(&tree);
        Reference ref;
        // Пустое дерево проверяется до первой вставки не для порядка: цвет
        // часового больше нигде не виден. Подъём после вставки не сверяется с
        // корнем вовсе — он останавливается только потому, что родитель корня
        // часовой, а часовой чёрный. Стоит часовому покраснеть, и первая же
        // тройка узлов перекрасит его обратно (дядя корня — это он), успев
        // один раз перекрасить неправильно. Увидеть это можно только здесь.
        Validate("пустое дерево", &tree, ref);

        const unsigned count = 40 + Next(40);
        for (unsigned i = 0; i < count; ++i) {
            InsertKey(&tree, &ref, Next(500), i);
        }

        const auto size = ref.size();
        const std::size_t from = Next(static_cast<unsigned>(size) + 1);
        const std::size_t to = from + Next(static_cast<unsigned>(size - from) + 1);

        Node* const first = NodeAt(&tree, from);
        Node* const last = NodeAt(&tree, to);

        auto ref_first = ref.begin();
        std::advance(ref_first, from);
        auto ref_last = ref.begin();
        std::advance(ref_last, to);
        const bool last_is_end = ref_last == ref.end();
        const unsigned last_key = last_is_end ? 0 : ref_last->first;

        Node* returned = nullptr;
        nfs::stl::EraseRange<HostTraits>(&tree, &returned, first, last);
        ref.erase(ref_first, ref_last);

        if (last_is_end) {
            if (returned != tree.head) {
                Fail("erase(диапазон)", "конец диапазона вернулся не как end()");
            }
        } else if (returned == tree.head || returned->value.key != last_key) {
            Fail("erase(диапазон)", "вернулся не конец диапазона");
        }
        Validate("erase(диапазон)", &tree, ref);

        // И тот самый короткий путь: begin()..end() уходит в ClearAll.
        Node* cleared = nullptr;
        nfs::stl::EraseRange<HostTraits>(&tree, &cleared, tree.head->left, tree.head);
        ref.clear();
        if (cleared != tree.head) {
            Fail("erase(всё)", "вернулся не end()");
        }
        Validate("erase(всё)", &tree, ref);

        // Дерево после этого обязано остаться рабочим.
        InsertKey(&tree, &ref, 42, 42);
        Validate("erase(всё), затем вставка", &tree, ref);

        nfs::stl::Tidy<HostTraits>(&tree);
        CheckBalance("erase(диапазон)");
    }
}

}  // namespace

int main() {
    TestInsertOrders();
    TestEraseOrders();
    TestMixed();
    TestEraseRange();

    // Ни одна проверка не должна была разбудить оригинал: обе дороги туда —
    // «слишком длинная карта» и «недопустимый итератор» — означают, что тест
    // сам сделал то, чего игра не делает, и проверил в итоге неизвестно что.
    if (nfs::detail::g_original_calls != 0) {
        printf("  ПРОВАЛ  тест ушёл в оригинал %d раз(а)\n",
               nfs::detail::g_original_calls);
        ++g_failures;
    }

    if (g_failures != 0) {
        printf("\nПРОВАЛОВ: %d\n", g_failures);
        return 1;
    }
    puts("\nвсе проверки прошли");
    return 0;
}
