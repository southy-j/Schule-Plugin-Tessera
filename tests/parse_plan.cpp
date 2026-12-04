#include "plan.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

namespace {

int g_fails = 0;

std::string read_file(const char *path) {
  std::ifstream in(path);
  if (!in) {
    std::fprintf(stderr, "cannot read %s\n", path);
    std::exit(1);
  }
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

void expect(bool ok, const char *what) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", what);
    g_fails++;
  }
}

const char *mark_name(schule_plan::Mark mark) {
  switch (mark) {
    case schule_plan::Mark::Empty: return "empty";
    case schule_plan::Mark::Regular: return "regular";
    case schule_plan::Mark::Subject: return "subject";
    case schule_plan::Mark::Cover: return "cover";
    case schule_plan::Mark::Cancel: return "cancel";
    case schule_plan::Mark::Exam: return "exam";
  }
  return "?";
}

void dump(const schule_plan::Grid &grid) {
  std::fprintf(stderr, "rows %d\n", grid.rows);
  for (int row = 0; row < grid.rows; row++) {
    std::fprintf(stderr, "  hour '%s'\n", grid.hour[row]);
    for (int day = 0; day < schule_plan::Grid::kDays; day++) {
      const schule_plan::Cell &cell = grid.cell[row][day];
      std::fprintf(stderr, "    %d %s '%s' / '%s'\n", day, mark_name(cell.mark), cell.subject, cell.other);
    }
  }
}

void expect_cell(const schule_plan::Grid &grid, int row, int day, const char *subject, const char *other,
                 schule_plan::Mark mark, const char *what) {
  const schule_plan::Cell &cell = grid.cell[row][day];
  bool ok = std::strcmp(cell.subject, subject) == 0 && std::strcmp(cell.other, other) == 0 && cell.mark == mark;
  if (!ok) {
    std::fprintf(stderr, "FAIL %s: got %s '%s' / '%s'\n", what, mark_name(cell.mark), cell.subject, cell.other);
    g_fails++;
  }
}

void expect_empty_row(const schule_plan::Grid &grid, int row, const char *what) {
  for (int day = 0; day < schule_plan::Grid::kDays; day++) {
    expect_cell(grid, row, day, "", "", schule_plan::Mark::Empty, what);
  }
}

void expect_grid(const schule_plan::Grid &grid, const char *label) {
  expect(grid.rows == 6, label);
  if (grid.rows != 6) {
    dump(grid);
    return;
  }
  expect(std::strcmp(grid.hour[0], "1\n08:00") == 0, "hour 1");
  expect(std::strcmp(grid.hour[1], "2\n09:00") == 0, "hour 2");
  expect(std::strcmp(grid.hour[2], "3\n10:00") == 0, "hour 3");
  expect(std::strcmp(grid.hour[3], "4\n10:35") == 0, "hour 4");
  expect(std::strcmp(grid.hour[4], "5\n11:35") == 0, "hour 5");
  expect(std::strcmp(grid.hour[5], "6\n12:25") == 0, "hour 6");
  expect_cell(grid, 0, 0, "Deutsch", "", schule_plan::Mark::Regular, "Mo 1");
  expect_cell(grid, 0, 1, "Englisch", "", schule_plan::Mark::Regular, "Di 1");
  expect_cell(grid, 0, 2, "Mathematik", "", schule_plan::Mark::Regular, "Mi 1");
  expect_cell(grid, 0, 3, "Geschichte", "", schule_plan::Mark::Regular, "Do 1");
  expect_cell(grid, 0, 4, "Sport", "", schule_plan::Mark::Regular, "Fr 1");
  expect_cell(grid, 1, 0, "Mathematik", "Deutsch", schule_plan::Mark::Subject, "Mo 2");
  expect_cell(grid, 1, 1, "Deutsch", "", schule_plan::Mark::Cancel, "Di 2");
  expect_cell(grid, 1, 2, "Chemie", "", schule_plan::Mark::Cover, "Mi 2");
  expect_cell(grid, 1, 3, "Physik", "", schule_plan::Mark::Cover, "Do 2");
  expect_cell(grid, 1, 4, "Musik", "", schule_plan::Mark::Exam, "Fr 2");
  expect_cell(grid, 2, 0, "Verfügung", "", schule_plan::Mark::Regular, "Mo 3");
  expect_cell(grid, 2, 1, "Englisch", "Deutsch", schule_plan::Mark::Subject, "Di 3");
  expect_cell(grid, 2, 2, "Französisch", "", schule_plan::Mark::Regular, "Mi 3");
  expect_cell(grid, 2, 3, "", "", schule_plan::Mark::Empty, "Do 3");
  expect_cell(grid, 2, 4, "Politik-Wirtschaft", "", schule_plan::Mark::Regular, "Fr 3");
  expect_empty_row(grid, 3, "hour 4 empty");
  expect_empty_row(grid, 4, "hour 5 empty");
  expect_empty_row(grid, 5, "hour 6 empty");
}

}  // namespace

int main() {
  using schule_plan::Grid;
  using schule_plan::Mark;
  using schule_plan::Week;

  Grid home;
  schule_plan::parse_plan(read_file("tests/fixtures/plan.py.txt"), home);
  expect_grid(home, "home assistant str()");

  Grid bench;
  schule_plan::parse_plan(read_file("tests/fixtures/plan.json.txt"), bench);
  expect_grid(bench, "bench json");

  Grid changed;
  schule_plan::parse_plan(
      "[{'Stunde': '4. 11:00 - 11:45', 'Mo': 'De \\u26a0\\ufe0f\\nX\\nR1', 'Di': '', 'Mi': '', 'Do': '', 'Fr': ''}]",
      changed);
  expect(changed.rows == 6, "changed rows");
  if (changed.rows == 6) {
    expect(std::strcmp(changed.hour[0], "1\n07:50") == 0, "missing hour 1 starts at 07:50");
    expect(std::strcmp(changed.hour[3], "4\n11:00") == 0, "changed hour");
    expect_cell(changed, 0, 0, "", "", Mark::Empty, "missing hour 1 stays empty");
    expect_cell(changed, 3, 0, "Deutsch", "", Mark::Subject, "changed without original");
    expect_empty_row(changed, 5, "missing hour 6 stays empty");
  } else {
    dump(changed);
  }

  Grid empty;
  schule_plan::parse_plan("[]", empty);
  expect(empty.rows == 0, "empty list");
  schule_plan::parse_plan("None", empty);
  expect(empty.rows == 0, "None");

  Grid brace;
  schule_plan::parse_plan("[{'Stunde': '1. 08:00 - 08:45', 'Mo': 'De }\\nT\\nR', 'Di': '', 'Mi': '', 'Do': '', 'Fr': ''}]",
                               brace);
  expect(brace.rows == 6, "brace inside a cell");
  if (brace.rows == 6) {
    expect(std::strcmp(brace.hour[0], "1\n08:00") == 0, "hour 1 keeps the plan time");
    expect_cell(brace, 0, 0, "Deutsch", "", Mark::Regular, "brace cell");
  } else {
    dump(brace);
  }

  Grid edges;
  schule_plan::parse_plan(
      "[{'Stunde': '5. 11:35 - 12:20', 'Mo': 'De\\nT\\nR', 'Di': '', 'Mi': '', 'Do': '', 'Fr': ''},"
      "{'Stunde': '2. 08:40 - 09:25', 'Mo': '', 'Di': 'Ma\\nT\\nR', 'Mi': '', 'Do': '', 'Fr': ''},"
      "{'Stunde': '8. 14:40 - 15:25', 'Mo': 'Sp\\nT\\nTH', 'Di': '', 'Mi': '', 'Do': '', 'Fr': ''}]",
      edges);
  expect(edges.rows == 8, "hours through 8");
  if (edges.rows == 8) {
    expect(std::strcmp(edges.hour[0], "1\n07:50") == 0, "inserted hour 1");
    expect(std::strcmp(edges.hour[1], "2\n08:40") == 0, "hour 2 kept");
    expect(std::strcmp(edges.hour[2], "3\n09:45") == 0, "gap hour 3");
    expect(std::strcmp(edges.hour[4], "5\n11:35") == 0, "hour 5 kept");
    expect(std::strcmp(edges.hour[5], "6\n12:25") == 0, "hour 6 still shown");
    expect(std::strcmp(edges.hour[6], "7\n13:50") == 0, "gap hour 7");
    expect(std::strcmp(edges.hour[7], "8\n14:40") == 0, "later hour kept");
    expect_cell(edges, 0, 0, "", "", Mark::Empty, "empty first cell");
    expect_cell(edges, 1, 1, "Mathematik", "", Mark::Regular, "Di 2");
    expect_cell(edges, 4, 0, "Deutsch", "", Mark::Regular, "Mo 5");
    expect_cell(edges, 7, 0, "Sport", "", Mark::Regular, "Mo 8");
    expect_empty_row(edges, 5, "empty hour 6");
  } else {
    dump(edges);
  }

  Grid bare;
  schule_plan::parse_plan("[{'Stunde': '1', 'Mo': 'De', 'Di': '', 'Mi': '', 'Do': '', 'Fr': ''}]", bare);
  expect(bare.rows == 6, "bare hour 1 still six rows");
  if (bare.rows == 6) expect(std::strcmp(bare.hour[0], "1\n07:50") == 0, "bare hour 1 starts at 07:50");

  Grid band;
  schule_plan::parse_plan(
      "[{'Stunde': '2. 08:40 - 09:25', 'Mo': 'De\\nT\\nR', 'Di': 'De \\u274c\\nAlt\\nR1', 'Mi': '', 'Do': '', 'Fr': ''}]",
      band);
  schule_plan::Term terms[2]{};
  terms[0].year = 2026;
  terms[0].month = 12;
  terms[0].day = 2;
  terms[0].start_min = 14 * 60;
  terms[0].end_min = 15 * 60;
  schule_plan::copy_text(terms[0].title, sizeof(terms[0].title), "Bandprobe");
  terms[1].year = 2026;
  terms[1].month = 12;
  terms[1].day = 1;
  terms[1].start_min = 8 * 60 + 40;
  terms[1].end_min = 9 * 60 + 25;
  schule_plan::copy_text(terms[1].title, sizeof(terms[1].title), "Chor");
  schule_plan::apply_terms(band, terms, 2, 2026, 11, 30);
  expect(band.rows == 7, "band extends through hour 7");
  if (band.rows == 7) {
    expect(std::strcmp(band.hour[6], "7\n13:50") == 0, "hour 7 starts at 13:50");
    expect(std::strcmp(band.cell[6][2].event, "Bandprobe") == 0, "Wednesday 14:00 is hour 7");
    expect(band.cell[6][2].mark == Mark::Empty, "event cell stays empty");
    expect(band.cell[6][2].subject[0] == 0, "event does not invent a subject");
    expect_cell(band, 1, 0, "Deutsch", "", Mark::Regular, "Monday lesson stays");
    expect(std::strcmp(band.cell[1][0].event, "") == 0, "Monday hour 2 has no event");
    expect_cell(band, 1, 1, "Deutsch", "", Mark::Cancel, "cancelled lesson stays red");
    expect(std::strcmp(band.cell[1][1].event, "Chor") == 0, "event beside the subject");
  } else {
    dump(band);
  }

  char name[32];
  schule_plan::student_first_name("sensor.schule_elisa_lausch_weekly_schedule_json", name, sizeof(name));
  expect(std::strcmp(name, "Elisa") == 0, "Elisa");
  schule_plan::student_first_name("sensor.schule_anna_berg_weekly_schedule_json", name, sizeof(name));
  expect(std::strcmp(name, "Anna") == 0, "Anna");
  schule_plan::student_first_name("sensor.temperature", name, sizeof(name));
  expect(name[0] == 0, "not a timetable");

  Week dated = schule_plan::read_week("KW 49 (2026-11-30)");
  expect(dated.kind == Week::Kind::Dated && dated.number == 49 && dated.year == 2026 && dated.day == 30 && dated.month == 11,
         "week 49");
  Week first = schule_plan::read_week("KW 1 (2026-01-05)");
  expect(first.kind == Week::Kind::Dated && first.number == 1 && first.day == 5 && first.month == 1, "week 1");
  expect(schule_plan::read_week("unknown").kind == Week::Kind::Blank, "unknown week");
  expect(schule_plan::read_week("").kind == Week::Kind::Blank, "empty week");

  if (g_fails) {
    std::fprintf(stderr, "%d failed\n", g_fails);
    return 1;
  }
  std::printf("ok\n");
  return 0;
}
