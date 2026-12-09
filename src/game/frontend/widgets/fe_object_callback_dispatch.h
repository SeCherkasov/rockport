#pragma once

namespace nfs::frontend {

// Borrowed dispatch prefix of the FEObjectCallback objects passed to the
// frontend object visitor. Derived callbacks store their own payload after it.
struct FEObjectCallbackDispatch {
    unsigned table;

    void RestoreBaseDispatch();
};

}  // namespace nfs::frontend
