#include "game/frontend/packages/fepackagelist.h"
#include "game/frontend/packages/fepackage.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::frontend {
int CompareNoCase_5aeda0(const char* first, const char* second);

namespace {
// FindNamedNode also serves callers that only establish this named prefix.
struct __attribute__((may_alias)) NamedNode {
    unsigned unk_00;
    NamedNode* next;
    unsigned unk_08;
    const char* name;
    unsigned nameHash;
};
static_assert(offsetof(NamedNode, next) == 4);
static_assert(offsetof(NamedNode, name) == 0xc);
static_assert(offsetof(NamedNode, nameHash) == 0x10);
}  // namespace

void* FEPackageList::FindNamedNode(const char* name, void* head) {
    const unsigned hash = str::HashUpperUnsigned(name);
    auto* node = static_cast<NamedNode*>(head);
    while (node != nullptr) {
        auto* const fields = static_cast<volatile NamedNode*>(node);
        const char* const text = fields->name;
        bool found;
        if (text == nullptr) {
            found = name == nullptr;
        } else if (hash != fields->nameHash) {
            found = false;
        } else {
            found = CompareNoCase_5aeda0(text, name) == 0;
        }
        if (found) {
            return node;
        }
        node = fields->next;
    }
    return nullptr;
}

FEPackage* FEPackageList::FindByName(const char* name) {
    return static_cast<FEPackage*>(FindNamedNode(
        name, static_cast<volatile FEPackageList*>(this)->head));
}

FEPackage* FEPackageList::InsertSorted(FEPackage* package) {
    auto* const list = static_cast<volatile FEPackageList*>(this);
    FEPackage* cursor = list->field_c;
    if (cursor != nullptr) {
        const int key = static_cast<volatile FEPackage*>(package)->sortKey;
        while (static_cast<volatile FEPackage*>(cursor)->sortKey > key) {
            cursor = static_cast<volatile FEPackage*>(cursor)->previous;
            if (cursor == nullptr) {
                break;
            }
        }
    }
    if (package != nullptr) {
        auto* const fields = static_cast<volatile FEPackage*>(package);
        if (cursor != nullptr) {
            auto* const previous = static_cast<volatile FEPackage*>(cursor);
            FEPackage* const next = previous->next;
            fields->next = next;
            if (next != nullptr) {
                static_cast<volatile FEPackage*>(next)->previous = package;
            }
            fields->previous = cursor;
            previous->next = package;
        } else {
            FEPackage* const first = list->head;
            fields->next = first;
            if (first != nullptr) {
                static_cast<volatile FEPackage*>(first)->previous = package;
            }
            fields->previous = nullptr;
            list->head = package;
        }
        if (list->field_c == cursor) {
            list->field_c = package;
        }
        const unsigned count = list->field_4;
        list->field_4 = count + 1u;
    }
    return cursor;
}

}  // namespace nfs::frontend
