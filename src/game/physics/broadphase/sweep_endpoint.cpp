#include "game/physics/broadphase/sweep.h"

#include "core/fill.h"

namespace nfs::physics {

void SweepEndpoint::Initialize(SweepEndpoint* interval, SweepEndpoint** root,
                               float key) {
    InitializeArgument(interval, root, key);
}

void SweepEndpoint::InitializeArgument(SweepEndpoint* interval,
                                       SweepEndpoint** root, const float& key) {
    // The two stored keys are raw words; comparisons reload the argument.
    unsigned bits;
    CopyWords(&bits, &key, 1);
    previous = nullptr;
    next = nullptr;
    CopyWords(&pendingKey, &bits, 1);
    CopyWords(&committedKey, &bits, 1);
    owner = interval;
    anchor = root;
    if (*root == nullptr) {
        *root = this;
        return;
    }
    SweepEndpoint* before = nullptr;
    for (SweepEndpoint* node = *root; node != nullptr; node = node->next) {
        if (!(node->pendingKey < static_cast<const volatile float&>(key))) break;
        before = node;
    }
    if (before != nullptr) {
        Relink(before, before->next);
    } else {
        SweepEndpoint* const head = *root;
        Relink(head->previous, head);
    }
}

void SweepEndpoint::Relink(SweepEndpoint* before, SweepEndpoint* after) {
    RelinkArguments(before, after);
}

void SweepEndpoint::RelinkArguments(SweepEndpoint* const& beforeArgument,
                                   SweepEndpoint* const& afterArgument) {
    SweepEndpoint** const root = anchor;
    if (*root == this) *root = next;
    if (previous != nullptr) previous->next = next;
    if (next != nullptr) next->previous = previous;
    SweepEndpoint* const before =
        static_cast<SweepEndpoint* const volatile&>(beforeArgument);
    next = nullptr;
    previous = nullptr;
    if (before != nullptr) {
        previous = before;
        before->next = this;
    }
    SweepEndpoint* const after =
        static_cast<SweepEndpoint* const volatile&>(afterArgument);
    if (after != nullptr) {
        next = after;
        after->previous = this;
        SweepEndpoint** const currentRoot = anchor;
        if (next == *currentRoot) *currentRoot = this;
    }
}

void SweepEndpoint::Detach() {
    SweepEndpoint** const root = anchor;
    if (*root == this) *root = next;
    if (previous != nullptr) previous->next = next;
    if (next != nullptr) next->previous = previous;
    next = nullptr;
    previous = nullptr;
}

int SweepEndpoint::Sort(SweepEndpoint* node) {
    int crossed = 0;
    while (node != nullptr) {
        SweepEndpoint* const following = node->next;
        float key;
        CopyWords(&key, &node->pendingKey, 1);
        CopyWords(&node->committedKey, &key, 1);
        SweepEndpoint* probe = node->previous;
        SweepEndpoint* target = nullptr;
        while (probe != nullptr && key < probe->committedKey) {
            target = probe;
            probe = probe->previous;
            ++crossed;
        }
        if (target != nullptr) {
            // Capture the destination before unlinking, as in the native walk.
            SweepEndpoint* const before = target->previous;
            node->Relink(before, target);
        } else {
            SweepEndpoint* walk = node->next;
            SweepEndpoint* last = nullptr;
            while (walk != nullptr && key > walk->committedKey) {
                last = walk;
                walk = walk->next;
                ++crossed;
            }
            if (last != nullptr) node->Relink(last, last->next);
        }
        ++crossed;
        node = following;
    }
    return crossed;
}

}  // namespace nfs::physics
