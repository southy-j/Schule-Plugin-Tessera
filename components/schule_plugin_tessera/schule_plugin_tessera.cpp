#include "schule_plugin_tessera.h"
#include "plan.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::schule_plugin_tessera {

using tessera::Font;
namespace ui = tessera::ui;
namespace plan = schule_plan;

namespace {

const char *kDayKey[plan::Grid::kDays] = {"mo", "di", "mi", "do", "fr"};
const char *kDayText[plan::Grid::kDays] = {"Mo", "Di", "Mi", "Do", "Fr"};
const char *kWeekdayKey[plan::Grid::kDays] = {"monday", "tuesday", "wednesday", "thursday", "friday"};

uint32_t mix(const std::string &text) {
  uint32_t hash = 2166136261u;
  for (unsigned char c : text) {
    hash ^= c;
    hash *= 16777619u;
  }
  return hash ^ static_cast<uint32_t>(text.size());
}

void show(lv_obj_t *obj, bool visible) {
  if (obj == nullptr) return;
  if (visible) lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

int at_least(int value, int floor) { return value < floor ? floor : value; }

int minutes_of(const char *hour) {
  const char *nl = std::strchr(hour, '\n');
  const char *text = nl != nullptr ? nl + 1 : hour;
  int h = 0, m = 0;
  if (std::sscanf(text, "%d:%d", &h, &m) != 2) return -1;
  return h * 60 + m;
}

// Monday is 0. The sensor's plan is already next week from Saturday, so the weekend
// shows that plan's Monday. The tile does not move the week itself.
int plan_day(uint32_t epoch) {
  if (epoch == 0) return 0;
  const tessera::LocalTime now = tessera::local_time(epoch);
  if (now.weekday >= 2 && now.weekday <= 6) return now.weekday - 2;
  return 0;
}

// One class for both sizes. create() sees how many cells the tile covers: four across
// is the week, anything smaller is one day.
class StundenplanTile : public tessera::Tile {
 public:
  explicit StundenplanTile(SchulePluginTessera *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    week_view_ = c.columns >= 4;
    lv_obj_clear_flag(c.parent, LV_OBJ_FLAG_SCROLLABLE);
    char name[40];
    plan::student_first_name(plugin_->schedule(), name, sizeof(name));
    if (name[0] != 0) {
      plan::copy_text(title_, sizeof(title_), tessera::fill(plugin_->text("heading"), "name", name));
    } else {
      plan::copy_text(title_, sizeof(title_), plugin_->text("heading_plain"));
    }

    title_label_ = ui::label(c.parent, Font::TITLE, theme::INK);
    week_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_style_text_align(title_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_align(week_label_, LV_TEXT_ALIGN_CENTER, 0);
    if (week_view_) {
      for (int day = 0; day < plan::Grid::kDays; day++) {
        day_[day] = ui::label(c.parent, Font::BODY, theme::MUTED);
        lv_obj_set_style_text_align(day_[day], LV_TEXT_ALIGN_CENTER, 0);
        ui::set_text(day_[day], plugin_->text(kDayKey[day]));
      }
    } else {
      day_name_ = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
      lv_obj_set_style_text_align(day_name_, LV_TEXT_ALIGN_CENTER, 0);
    }
    const int days = week_view_ ? plan::Grid::kDays : 1;
    for (int row = 0; row < plan::Grid::kRows; row++) {
      hour_[row] = ui::text(c.parent, Font::BODY, theme::INK);
      lv_obj_set_style_text_align(hour_[row], LV_TEXT_ALIGN_CENTER, 0);
      for (int day = 0; day < days; day++) {
        block_[row][day] = ui::block(c.parent, theme::CARD);
        lv_obj_set_style_pad_all(block_[row][day], 0, 0);
        word_[row][day] = ui::text(block_[row][day], Font::BODY, theme::INK);
        lv_obj_set_style_text_align(word_[row][day], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_bg_opa(word_[row][day], LV_OPA_TRANSP, 0);
      }
    }
  }

  void on_state(JsonObjectConst) override { paint(); }
  void on_tick(uint32_t) override { paint(); }
  void on_theme() override {
    dirty_ = true;
    paint();
  }

 private:
  void place(lv_obj_t *obj, int x, int y, int w, int h) {
    if (obj == nullptr) return;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= width_) x = width_ - 1;
    if (y >= height_) y = height_ - 1;
    if (x + w > width_) w = width_ - x;
    if (y + h > height_) h = height_ - y;
    lv_obj_set_pos(obj, x, at_least(y, 0));
    lv_obj_set_size(obj, at_least(w, 1), at_least(h, 1));
  }

  void paint_block(lv_obj_t *block, plan::Mark mark) {
    if (mark == plan::Mark::Cancel) {
      lv_obj_set_style_bg_color(block, ui::card_color(tessera::CardColor::RED), 0);
      lv_obj_set_style_bg_opa(block, LV_OPA_COVER, 0);
      return;
    }
    if (mark == plan::Mark::Subject) {
      lv_obj_set_style_bg_color(block, ui::card_color(tessera::CardColor::YELLOW), 0);
      lv_obj_set_style_bg_opa(block, LV_OPA_COVER, 0);
      return;
    }
    ui::set_fill(block, tessera::Tone::NORMAL, mark == plan::Mark::Empty ? theme::CARD : theme::RAISED);
  }

  std::string subject_text(const plan::Cell &lesson, Font face, int width) {
    if (lesson.mark == plan::Mark::Empty || lesson.subject[0] == 0) return "";
    std::string top = lesson.subject;
    if (lesson.code[0] != 0 && ui::text_width(top, face) > width) top = lesson.code;
    return top;
  }

  std::string lesson_text(const plan::Cell &lesson, Font face, int width) {
    std::string subject = subject_text(lesson, face, width);
    if (lesson.event[0] == 0) return subject;
    if (subject.empty()) return lesson.event;
    return subject + "\n" + lesson.event;
  }

  void paint() {
    if (title_label_ == nullptr) return;
    static const std::string none;
    const std::string &blob =
        (plugin_->plan() != nullptr && plugin_->plan()->has_state()) ? plugin_->plan()->state : none;
    const std::string &week_state =
        (plugin_->week() != nullptr && plugin_->week()->has_state()) ? plugin_->week()->state : none;
    const int day = plan_day(tessera::epoch());
    uint32_t hash = mix(blob) ^ (mix(week_state) << 1) ^ plugin_->terms_mark();
    if (!week_view_) hash ^= static_cast<uint32_t>(day + 1);
    if (seen_ && hash == seen_hash_ && !dirty_) return;
    seen_ = true;
    seen_hash_ = hash;
    dirty_ = false;
    shown_day_ = day;

    const bool waiting = plugin_->plan() == nullptr || !plugin_->plan()->has_state() || blob.empty();
    if (waiting) plan::parse_plan("", grid_);
    else plan::parse_plan(blob, grid_);
    plan::Week week = plan::read_week(week_state);
    if (week.kind == plan::Week::Kind::Dated) {
      plan::apply_terms(grid_, plugin_->terms(), plugin_->term_count(), week.year, week.month, week.day);
    }

    std::string week_line;
    if (waiting) {
      week_line = plugin_->text("loading");
    } else if (week.kind == plan::Week::Kind::Dated) {
      char date[8];
      std::snprintf(date, sizeof(date), "%02d.%02d.", week.day, week.month);
      week_line = tessera::fill(plugin_->text("week"), "week", std::to_string(week.number));
      week_line = tessera::fill(week_line.c_str(), "day", date);
    } else if (week.kind == plan::Week::Kind::Raw) {
      week_line = week.raw;
    } else if (grid_.rows == 0) {
      week_line = plugin_->text("empty");
    }
    if (week_view_) layout_week(week_line);
    else layout_day(week_line);
  }

  void layout_week(const std::string &week_line) {
    const int pad = at_least(ui::px(3), 1);
    const int gap = at_least(ui::px(2), 1);
    const int inner = width_ - 2 * pad;
    Font title_font = Font::TITLE;
    for (Font face : {Font::TITLE, Font::BODY_LARGE, Font::BODY}) {
      title_font = face;
      if (ui::text_width(title_, face) <= inner) break;
    }
    ui::set_font(title_label_, title_font);
    ui::set_text(title_label_, title_);
    ui::set_color(title_label_, theme::INK);
    const int title_h = ui::line_height(title_font);
    place(title_label_, pad, pad, at_least(inner, 1), title_h);

    int y = pad + title_h;
    const bool has_week = !week_line.empty();
    show(week_label_, has_week);
    if (has_week) {
      ui::set_text(week_label_, week_line);
      ui::set_color(week_label_, theme::MUTED);
      const int week_h = ui::line_height(Font::BODY);
      place(week_label_, pad, y, at_least(inner, 1), week_h);
      y += week_h;
    }

    const int body_h = ui::line_height(Font::BODY);
    y += gap;
    const int grid_top = y + body_h + gap;
    const int grid_h = height_ - grid_top - pad;
    const int rows = grid_.rows;
    const int row_h = rows > 0 && grid_h > 0 ? (grid_h - (rows - 1) * gap) / rows : 0;
    const bool show_grid = rows > 0 && row_h > 0;
    const bool two = show_grid && row_h >= body_h * 2;
    const Font face = (show_grid && row_h >= ui::line_height(Font::BODY_LARGE)) ? Font::BODY_LARGE : Font::BODY;
    const int line_h = ui::line_height(face);

    int hour_w = ui::text_width("00:00", Font::BODY) + ui::px(4);
    if (hour_w > width_ / 5) hour_w = width_ / 5;
    if (hour_w < 1) hour_w = 1;
    const int cell_w = (inner - hour_w - 5 * gap) / plan::Grid::kDays;
    const int cell = cell_w > 0 ? cell_w : 1;
    int inset = ui::px(2);
    if (inset * 2 + 4 > cell) inset = 0;
    const int text_w = at_least(cell - 2 * inset, 1);
    const int x0 = pad + hour_w + gap;

    for (int day = 0; day < plan::Grid::kDays; day++) {
      show(day_[day], show_grid);
      if (!show_grid) {
        place(day_[day], 0, 0, 1, 1);
        continue;
      }
      ui::set_color(day_[day], theme::MUTED);
      const char *label = plugin_->text(kDayKey[day]);
      if (label[0] == 0) label = kDayText[day];
      ui::set_text(day_[day], label);
      place(day_[day], x0 + day * (cell + gap), y, cell, body_h);
    }

    for (int row = 0; row < plan::Grid::kRows; row++) {
      const bool on = show_grid && row < rows;
      show(hour_[row], on);
      if (!on) place(hour_[row], 0, 0, 1, 1);
      if (on) {
        std::string hour = grid_.hour[row];
        if (!two) {
          size_t nl = hour.find('\n');
          if (nl != std::string::npos) hour.resize(nl);
        }
        const int lines = (!hour.empty() && hour.find('\n') != std::string::npos) ? 2 : 1;
        int hour_h = body_h * lines;
        if (hour_h > row_h) hour_h = row_h;
        const int hour_y = grid_top + row * (row_h + gap) + (row_h - hour_h) / 2;
        ui::set_font(hour_[row], Font::BODY);
        ui::set_color(hour_[row], theme::INK);
        ui::set_text(hour_[row], hour);
        place(hour_[row], pad, hour_y, hour_w, hour_h);
      }
      for (int day = 0; day < plan::Grid::kDays; day++) {
        show(block_[row][day], on);
        if (!on) {
          place(block_[row][day], 0, 0, 1, 1);
          lv_obj_set_pos(word_[row][day], 0, 0);
          lv_obj_set_size(word_[row][day], 1, 1);
          continue;
        }
        const plan::Cell &lesson = grid_.cell[row][day];
        const int row_y = grid_top + row * (row_h + gap);
        place(block_[row][day], x0 + day * (cell + gap), row_y, cell, row_h);
        paint_block(block_[row][day], lesson.mark);
        const std::string shown = lesson_text(lesson, face, text_w);
        int lines = shown.find('\n') == std::string::npos ? 1 : 2;
        int text_h = line_h * lines;
        if (text_h > row_h) text_h = row_h;
        ui::set_font(word_[row][day], face);
        ui::set_color(word_[row][day], theme::INK);
        ui::set_text(word_[row][day], shown);
        lv_obj_set_pos(word_[row][day], inset, (row_h - text_h) / 2);
        lv_obj_set_size(word_[row][day], text_w, at_least(text_h, 1));
      }
    }
  }

  void layout_day(const std::string &week_line) {
    const int pad = at_least(ui::px(3), 1);
    const int gap = at_least(ui::px(2), 1);
    const int inner = at_least(width_ - 2 * pad, 1);
    // The day shows every hour row, including an empty first or last lesson.
    int used[plan::Grid::kRows];
    int count = 0;
    for (int row = 0; row < grid_.rows && count < plan::Grid::kRows; row++) used[count++] = row;

    Font title_font = Font::BODY_LARGE;
    for (Font face : {Font::TITLE, Font::BODY_LARGE, Font::BODY}) {
      title_font = face;
      if (ui::text_width(title_, face) <= inner) break;
    }
    ui::set_font(title_label_, title_font);
    ui::set_text(title_label_, title_);
    ui::set_color(title_label_, theme::INK);
    const int title_h = ui::line_height(title_font);
    place(title_label_, pad, pad, inner, title_h);

    const char *weekday = plugin_->text(kWeekdayKey[shown_day_]);
    if (weekday[0] == 0) weekday = kDayText[shown_day_];
    ui::set_text(day_name_, weekday);
    ui::set_color(day_name_, theme::INK);
    const int name_h = ui::line_height(Font::BODY);
    place(day_name_, pad, pad + title_h, inner, name_h);

    const int body_h = ui::line_height(Font::BODY);
    int y = pad + title_h + name_h + gap;
    auto fits = [&](int space) {
      if (count == 0 || space < body_h) return 0;
      int n = (space + gap) / (body_h + gap);
      return n > count ? count : n;
    };
    const int room = height_ - pad - y;
    const bool week_keeps_lessons = count == 0 || fits(room - body_h - gap) == fits(room);
    const bool show_week = !week_line.empty() && week_keeps_lessons && (count == 0 || fits(room - body_h - gap) > 0);
    show(week_label_, show_week);
    if (show_week) {
      ui::set_text(week_label_, week_line);
      ui::set_color(week_label_, theme::MUTED);
      place(week_label_, pad, y, inner, body_h);
      y += body_h + gap;
    }

    const int space = height_ - pad - y;
    int n = fits(space);
    int start = 0;
    if (n > 0 && n < count) {
      int now_min = -1;
      const uint32_t now = tessera::epoch();
      if (now != 0) {
        const tessera::LocalTime clock = tessera::local_time(now);
        now_min = clock.hour * 60 + clock.minute;
      }
      int current = 0;
      for (int i = 0; i < count && now_min >= 0; i++) {
        const int began = minutes_of(grid_.hour[used[i]]);
        if (began >= 0 && began <= now_min) current = i;
      }
      start = current;
      if (start + n > count) start = count - n;
    }
    const int row_h = n > 0 ? (space - (n - 1) * gap) / n : 0;
    const Font face = row_h >= ui::line_height(Font::BODY_LARGE) ? Font::BODY_LARGE : Font::BODY;
    int hour_w = ui::text_width("00:00", Font::BODY) + ui::px(4);
    if (hour_w > width_ / 3) hour_w = width_ / 3;
    if (hour_w < 1) hour_w = 1;
    const int cell = at_least(inner - hour_w - gap, 1);
    int inset = ui::px(2);
    if (inset * 2 + 4 > cell) inset = 0;
    const int text_w = at_least(cell - 2 * inset, 1);

    for (int slot = 0; slot < plan::Grid::kRows; slot++) {
      const bool on = slot < n;
      show(hour_[slot], on);
      show(block_[slot][0], on);
      if (!on) {
        place(hour_[slot], 0, 0, 1, 1);
        place(block_[slot][0], 0, 0, 1, 1);
        lv_obj_set_pos(word_[slot][0], 0, 0);
        lv_obj_set_size(word_[slot][0], 1, 1);
        continue;
      }
      const int source = used[start + slot];
      const plan::Cell &lesson = grid_.cell[source][shown_day_];
      const int row_y = y + slot * (row_h + gap);
      std::string hour = grid_.hour[source];
      size_t nl = hour.find('\n');
      if (nl != std::string::npos) hour.resize(nl);
      ui::set_font(hour_[slot], Font::BODY);
      ui::set_color(hour_[slot], theme::INK);
      ui::set_text(hour_[slot], hour);
      place(hour_[slot], pad, row_y, hour_w, row_h);
      place(block_[slot][0], pad + hour_w + gap, row_y, cell, row_h);
      paint_block(block_[slot][0], lesson.mark);
      const std::string shown = lesson_text(lesson, face, text_w);
      int shown_h = ui::line_height(face);
      if (shown.find('\n') != std::string::npos) shown_h *= 2;
      if (row_h > 0 && shown_h > row_h) shown_h = row_h;
      ui::set_font(word_[slot][0], face);
      ui::set_color(word_[slot][0], theme::INK);
      ui::set_text(word_[slot][0], shown);
      lv_obj_set_pos(word_[slot][0], inset, (row_h - shown_h) / 2);
      lv_obj_set_size(word_[slot][0], text_w, at_least(shown_h, 1));
    }
  }

  SchulePluginTessera *plugin_;
  plan::Grid grid_{};
  char title_[80]{};
  int width_ = 0;
  int height_ = 0;
  int shown_day_ = 0;
  bool week_view_ = true;
  uint32_t seen_hash_ = 0;
  bool seen_ = false;
  bool dirty_ = true;
  lv_obj_t *title_label_{};
  lv_obj_t *week_label_{};
  lv_obj_t *day_name_{};
  lv_obj_t *day_[plan::Grid::kDays]{};
  lv_obj_t *hour_[plan::Grid::kRows]{};
  lv_obj_t *block_[plan::Grid::kRows][plan::Grid::kDays]{};
  lv_obj_t *word_[plan::Grid::kRows][plan::Grid::kDays]{};
};

}  // namespace

void SchulePluginTessera::set_schedule(const std::string &entity_id) {
  plan::copy_text(schedule_, sizeof(schedule_), entity_id);
}

void SchulePluginTessera::setup() {
  add_tile("woche", [this]() { return new StundenplanTile(this); });
  add_tile("tag", [this]() { return new StundenplanTile(this); });
}

}  // namespace esphome::schule_plugin_tessera

namespace esphome::schule_plugin_tessera {
namespace {

const char *kSchultermine = "calendar.schule_elisa_lausch_schultermine";

bool read_clock(const char *text, int &year, int &month, int &day, int &minute, bool &all_day) {
  year = month = day = minute = 0;
  all_day = false;
  if (text == nullptr || text[0] == 0) return false;
  int hour = 0, min = 0;
  if (std::sscanf(text, "%d-%d-%dT%d:%d", &year, &month, &day, &hour, &min) == 5) {
    minute = hour * 60 + min;
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
  }
  if (std::sscanf(text, "%d-%d-%d", &year, &month, &day) == 3) {
    all_day = true;
    minute = -1;
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
  }
  return false;
}

}  // namespace

void SchulePluginTessera::ask_terms() {
  plan::Week week = plan::read_week(week_ != nullptr && week_->has_state() ? week_->state : "");
  JsonDocument request;
  request["ask"] = "call_service:calendar.get_events";
  request["data"]["entity_id"] = kSchultermine;
  if (week.kind == plan::Week::Kind::Dated) {
    char start[32];
    char end[32];
    std::snprintf(start, sizeof(start), "%04d-%02d-%02dT00:00:00", week.year, week.month, week.day);
    int year = week.year, month = week.month, day = week.day;
    plan::shift_date(year, month, day, 5);
    std::snprintf(end, sizeof(end), "%04d-%02d-%02dT00:00:00", year, month, day);
    request["data"]["start_date_time"] = start;
    request["data"]["end_date_time"] = end;
  } else {
    request["data"]["duration"]["days"] = 7;
  }
  asked_ = tessera::send(this, request.as<JsonObjectConst>());
  asked_ticks_ = 0;
}

void SchulePluginTessera::take_terms(JsonVariantConst events) {
  JsonArrayConst list = events.as<JsonArrayConst>();
  if (list.isNull()) return;
  term_count_ = 0;
  for (JsonObjectConst event : list) {
    if (term_count_ >= static_cast<int>(sizeof(terms_) / sizeof(terms_[0]))) break;
    const char *summary = event["summary"] | "";
    if (summary[0] == 0) summary = event["title"] | "";
    if (summary[0] == 0) continue;
    int year = 0, month = 0, day = 0, start_min = 0, end_min = -1;
    bool all_day = false;
    if (!read_clock(event["start"] | "", year, month, day, start_min, all_day)) continue;
    int ey = 0, em = 0, ed = 0, end_clock = 0;
    bool end_all = false;
    if (read_clock(event["end"] | "", ey, em, ed, end_clock, end_all) && !end_all && !all_day) end_min = end_clock;
    plan::Term &term = terms_[term_count_++];
    term = {};
    term.year = year;
    term.month = month;
    term.day = day;
    term.start_min = all_day ? -1 : start_min;
    term.end_min = end_min;
    plan::copy_text(term.title, sizeof(term.title), summary);
  }
  terms_mark_++;
}

void SchulePluginTessera::on_ready() { wait_ = 0; }

void SchulePluginTessera::on_interval(uint32_t) {
  if (week_ != nullptr && week_->has_state() && week_->state != week_seen_) {
    week_seen_ = week_->state;
    asked_ = 0;
    wait_ = 0;
  }
  if (asked_ != 0) {
    if (++asked_ticks_ > 240) asked_ = 0;
    return;
  }
  if (wait_ > 0) {
    wait_--;
    return;
  }
  ask_terms();
  if (asked_ == 0) wait_ = 40;
}

void SchulePluginTessera::on_message(JsonObjectConst message) {
  if ((message["re"] | 0u) != asked_) return;
  asked_ = 0;
  wait_ = 10 * 60 * 4;
  if (!(message["ok"] | false)) return;
  JsonVariantConst result = message["result"];
  JsonVariantConst events = result["service_response"][kSchultermine]["events"];
  if (!events.is<JsonArrayConst>()) events = result["response"][kSchultermine]["events"];
  if (!events.is<JsonArrayConst>()) events = result[kSchultermine]["events"];
  if (!events.is<JsonArrayConst>()) return;
  take_terms(events);
}

}  // namespace esphome::schule_plugin_tessera
