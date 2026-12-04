#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// The Wochenplan JSON sensor already publishes the week to show. From Saturday its
// plan attribute is the next week, so the tile never moves the week on its own.

namespace schule_plan {

enum class Mark : uint8_t { Empty = 0, Regular, Subject, Cover, Cancel, Exam };

struct Cell {
  char subject[48];
  char code[24];
  char other[48];
  char other_code[24];
  char event[48];
  Mark mark;
};

struct Grid {
  static constexpr int kRows = 12;
  static constexpr int kDays = 5;
  char hour[kRows][24];
  Cell cell[kRows][kDays];
  int rows = 0;
};

struct Week {
  enum class Kind : uint8_t { Blank, Dated, Raw } kind = Kind::Blank;
  int number = 0;
  int year = 0;
  int day = 0;
  int month = 0;
  char raw[48]{};
};

// One Schultermine event, already expanded by the calendar. start_min is minutes
// from midnight, or -1 when the event has no clock time.
struct Term {
  int year = 0;
  int month = 0;
  int day = 0;
  int start_min = -1;
  int end_min = -1;
  char title[48]{};
};

// `blob` is the plan attribute as the screen receives it: Python's str() of the list
// (Home Assistant) or JSON (the Tessera bench). Both use the same cells.
// Once the plan has any lesson, hours 1 through 6 are always rows. Hour 1 starts at
// 07:50 when that lesson is missing. A later hour stays. An empty cell stays empty.
void parse_plan(const std::string &blob, Grid &grid);
// Draws Schultermine onto the hour each event overlaps. Hour 1 is 07:50–08:35.
// A subject, and its red or yellow mark, stay. The event title is added beside it.
// monday_* is the Monday of the week the sensor already named.
void apply_terms(Grid &grid, const Term *terms, int count, int monday_year, int monday_month, int monday_day);
void shift_date(int &year, int &month, int &day, int days);
Week read_week(const std::string &state);

// "Stundenplan Elisa" comes from sensor.schule_elisa_lausch_weekly_schedule_json.
// Writes the first name, or nothing when the id is not a Wochenplan JSON sensor.
void student_first_name(const char *entity_id, char *out, size_t out_size);

void copy_text(char *dst, size_t dst_size, const std::string &src);

}  // namespace schule_plan
