#include "game/race/objects/gameplay_object.h"

namespace nfs::race {

constinit GameplayObject* GameplayObjectRegistry::heads_[kHeadCount]{};

void GameplayObject::Link(unsigned kind) {
    Link(kind, GameplayObjectRegistry::Head(kind));
}

void GameplayObject::Link(unsigned kind, GameplayObject* head) {
    if (head == nullptr) {
        next = this;
        previous = this;
        GameplayObjectRegistry::Head(kind) = this;
        return;
    }
    next = head;
    // The native insertion reads the head again after publishing next.
    previous = GameplayObjectRegistry::Head(kind)->previous;
    previous->next = this;
    next->previous = this;
}

void GameplayObject::Unlink() {
    next->previous = previous;
    previous->next = next;
    for (unsigned kind = 0; kind != GameplayObjectRegistry::kHeadCount; ++kind) {
        if (GameplayObjectRegistry::Head(kind) == this) {
            GameplayObject* const successor = next;
            GameplayObjectRegistry::Head(kind) = successor == this ? nullptr : successor;
        }
    }
    next = nullptr;
    previous = nullptr;
}

GameplayObject* GameplayObjectRegistry::Find(unsigned kind, unsigned key) {
    GameplayObject* entry = Head(kind);
    if (entry == nullptr) { return nullptr; }
    do {
        if (entry->attributes.Key() == key) { return entry; }
        entry = entry->next;
    } while (entry != Head(kind) && entry != nullptr);
    return nullptr;
}
GameplayObject* GameplayObjectRegistry::FindActivity(unsigned key) { return Find(kActivity, key); }
GameplayObject* GameplayObjectRegistry::FindCharacter(unsigned key) { return Find(kCharacter, key); }
GameplayObject* GameplayObjectRegistry::FindRoute(unsigned key) { return Find(kRoute, key); }
GameplayObject* GameplayObjectRegistry::FindMarker(unsigned key) {
    GameplayObject* volatile& head = Head(kMarker);
    GameplayObject* entry = head;
    if (entry == nullptr) { return nullptr; }
    do {
        if (entry->attributes.Key() == key) { return entry; }
        entry = static_cast<volatile GameplayObject*>(entry)->next;
    } while (entry != head && entry != nullptr);
    return nullptr;
}

}  // namespace nfs::race
