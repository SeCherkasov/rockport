#pragma once

namespace nfs::runtime::english_calendar_names {

// HTTP dates always use English names. The built-in C time locale uses the
// same abbreviations; its full and abbreviated names for May share storage.
inline constexpr char kSunday[] = "Sunday";
inline constexpr char kJanuary[] = "January";
inline constexpr char kWeekdays[7][4] = {
    "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat",
};
inline constexpr char kMonths[12][4] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};

}  // namespace nfs::runtime::english_calendar_names
