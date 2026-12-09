#pragma once

namespace nfs::stl {

template <typename Value> struct Tree;
template <unsigned RestWords> struct Words;

namespace protected_trees {

Tree<Words<1>>* NodeTables();
Tree<Words<1>>* PendingSettlements();
Tree<Words<1>>* PendingUnsettlements();
Tree<Words<0>>* RegisteredKeys();

}  // namespace protected_trees
}  // namespace nfs::stl
