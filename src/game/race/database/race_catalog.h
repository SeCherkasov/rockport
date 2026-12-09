#pragma once

namespace nfs::attrib { struct CollectionHandle; }

namespace nfs::race {
struct RaceDatabase;
struct RaceParameters;

// Builds the database's race catalog from gameplay attribute collections.
class RaceCatalog final {
public:
    static bool IsRace(attrib::CollectionHandle& candidate);
    static unsigned Collect(RaceDatabase& database, RaceParameters* output);
};
}  // namespace nfs::race
