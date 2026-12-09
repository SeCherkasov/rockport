#include "game/video/playback/movie_catalog.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::video {
namespace {

struct MovieRow {
    const unsigned char* name;
    int code;
};
using MovieRows = MovieRow[42];
static_assert(sizeof(MovieRow) == 8);
static_assert(offsetof(MovieRow, code) == 4);
static_assert(sizeof(MovieRows) == MovieCatalog::kByteSize);

const MovieRows& CatalogRows() {
    static constinit MovieRows rows = {
        {copy::raw::rdata_0089AC80, 0},
        {copy::raw::rdata_0089AC74, 1},
        {copy::raw::rdata_0089AC68, 2},
        {copy::raw::rdata_0089AC5C, 3},
        {copy::raw::rdata_0089AC50, 4},
        {copy::raw::rdata_0089AC44, 5},
        {copy::raw::rdata_0089AC3C, 6},
        {copy::raw::rdata_0089AC34, 7},
        {copy::raw::rdata_0089AC2C, 8},
        {copy::raw::rdata_0089AC24, 9},
        {copy::raw::rdata_0089AC1C, 10},
        {copy::raw::rdata_0089AC14, 11},
        {copy::raw::rdata_0089AC0C, 12},
        {copy::raw::rdata_0089AC04, 13},
        {copy::raw::rdata_0089ABFC, 14},
        {copy::raw::rdata_0089ABF4, 15},
        {copy::raw::rdata_0089ABEC, 16},
        {copy::raw::rdata_0089ABE4, 17},
        {copy::raw::rdata_0089ABD4 + 0xc, 18},
        {copy::raw::rdata_0089ABD4, 19},
        {copy::raw::rdata_0089ABCC, 20},
        {copy::raw::rdata_0089ABC0, 21},
        {copy::raw::rdata_0089ABB4, 22},
        {copy::raw::rdata_0089ABA8, 23},
        {copy::raw::rdata_0089AB9C, 24},
        {copy::raw::rdata_0089AB90, 25},
        {copy::raw::rdata_0089AB84, 26},
        {copy::raw::rdata_0089AB78, 27},
        {copy::raw::rdata_0089AB6C + 0x8, 28},
        {copy::raw::rdata_0089AB6C, 29},
        {copy::raw::rdata_0089AB60 + 0x8, 30},
        {copy::raw::rdata_0089AB60, 31},
        {copy::raw::rdata_0089AB58, 32},
        {copy::raw::rdata_0089AB4C, 33},
        {copy::raw::rdata_0089AB40, 34},
        {copy::raw::rdata_0089AB34, 35},
        {copy::raw::rdata_0089AB28, 36},
        {copy::raw::rdata_0089AB1C, 37},
        {copy::raw::rdata_0089AB10, 38},
        {copy::raw::rdata_0089AB04, 39},
        {copy::raw::rdata_0089AAF8, 40},
        {copy::raw::rdata_0089AAF0, 41},
    };
    return rows;
}

}  // namespace

int MovieCatalog::FindCode(const char* name) {
    for (const volatile MovieRow& row : CatalogRows()) {
        if (str::CompareNoCase(name, reinterpret_cast<const char*>(row.name)) == 0) {
            return row.code;
        }
    }
    return -1;
}

}  // namespace nfs::video
