#include "plan.h"

#include <cstdio>
#include <cstring>

namespace schule_plan {
namespace {

const char *kCancel = "\xE2\x9D\x8C";
const char *kChange = "\xE2\x9A\xA0";
const char *kTeacher = "\xF0\x9F\x94\x81";
const char *kCycle = "\xF0\x9F\x94\x84";
const char *kRoom = "\xF0\x9F\x9A\xAA";
const char *kExam = "\xF0\x9F\x93\x9D";
const char *kVs16 = "\xEF\xB8\x8F";
const char *kDays[Grid::kDays] = {"Mo", "Di", "Mi", "Do", "Fr"};

struct Piece {
  std::string code;
  std::string orig;
  bool cancelled = false;
  bool changed = false;
  bool moved = false;
  bool room = false;
  bool exam = false;
};

int hex_value(char h) {
  if (h >= '0' && h <= '9') return h - '0';
  if (h >= 'a' && h <= 'f') return h - 'a' + 10;
  if (h >= 'A' && h <= 'F') return h - 'A' + 10;
  return -1;
}

void append_utf8(std::string &out, uint32_t cp) {
  if (cp > 1114111 || (cp >= 0xD800 && cp <= 0xDFFF)) return;
  if (cp < 0x80) {
    out.push_back(static_cast<char>(cp));
  } else if (cp < 0x800) {
    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp < 0x10000) {
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

bool read_quoted(const std::string &obj, size_t pos, char quote, std::string &out) {
  out.clear();
  while (pos < obj.size()) {
    unsigned char c = static_cast<unsigned char>(obj[pos]);
    if (c == '\\' && pos + 1 < obj.size()) {
      char n = obj[pos + 1];
      if (n == 'n') {
        out.push_back('\n');
        pos += 2;
        continue;
      }
      if (n == 'r') {
        pos += 2;
        continue;
      }
      if (n == 't') {
        out.push_back(' ');
        pos += 2;
        continue;
      }
      if (n == '\\' || n == '\'' || n == '"') {
        out.push_back(n);
        pos += 2;
        continue;
      }
      if (n == 'u' && pos + 5 < obj.size()) {
        int cp = 0;
        bool ok = true;
        for (int i = 0; i < 4; i++) {
          int v = hex_value(obj[pos + 2 + i]);
          if (v < 0) {
            ok = false;
            break;
          }
          cp = (cp << 4) | v;
        }
        if (ok) {
          pos += 6;
          if (cp >= 0xD800 && cp <= 0xDBFF && pos + 5 < obj.size() && obj[pos] == '\\' && obj[pos + 1] == 'u') {
            int lo = 0;
            bool low_ok = true;
            for (int i = 0; i < 4; i++) {
              int v = hex_value(obj[pos + 2 + i]);
              if (v < 0) {
                low_ok = false;
                break;
              }
              lo = (lo << 4) | v;
            }
            if (low_ok && lo >= 0xDC00 && lo <= 0xDFFF) {
              cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
              pos += 6;
            }
          }
          append_utf8(out, static_cast<uint32_t>(cp));
          continue;
        }
      }
      out.push_back(n);
      pos += 2;
      continue;
    }
    if (c == static_cast<unsigned char>(quote)) return true;
    out.push_back(static_cast<char>(c));
    pos++;
  }
  return false;
}

bool pull(const std::string &obj, const char *key, std::string &out) {
  const std::string patterns[] = {
      std::string("'") + key + "': '",
      std::string("'") + key + "':'",
      std::string("\"") + key + "\": \"",
      std::string("\"") + key + "\":\"",
  };
  for (const std::string &pattern : patterns) {
    size_t pos = obj.find(pattern);
    if (pos == std::string::npos) continue;
    return read_quoted(obj, pos + pattern.size(), pattern.back(), out);
  }
  return false;
}

bool is_break(const std::string &obj) {
  const char *true_values[] = {"'break': True", "'break':True", "'break': true", "'break':true",
                               "\"break\": true", "\"break\":true", "\"break\": True", "\"break\":True"};
  for (const char *value : true_values) {
    if (obj.find(value) != std::string::npos) return true;
  }
  return false;
}

bool has_mark(const std::string &text, const char *mark) { return text.find(mark) != std::string::npos; }

std::string strip_marks(std::string line) {
  const char *marks[] = {kCancel, kChange, kTeacher, kCycle, kRoom, kExam, kVs16};
  for (const char *mark : marks) {
    const std::string token(mark);
    size_t at = 0;
    while ((at = line.find(token, at)) != std::string::npos) line.erase(at, token.size());
  }
  std::string cleaned;
  bool space = false;
  for (unsigned char ch : line) {
    if (ch == ' ') {
      space = !cleaned.empty();
      continue;
    }
    if (space) cleaned.push_back(' ');
    space = false;
    cleaned.push_back(static_cast<char>(ch));
  }
  return cleaned;
}

bool has_lower(const std::string &text) {
  for (unsigned char ch : text) {
    if (ch >= 'a' && ch <= 'z') return true;
  }
  return false;
}

std::string subject_name(const std::string &code) {
  if (code == "De") return "Deutsch";
  if (code == "Ma") return "Mathematik";
  if (code == "En") return "Englisch";
  if (code == "Fr") return "Französisch";
  if (code == "Sp") return "Sport";
  if (code == "Ge") return "Geschichte";
  if (code == "Ku") return "Kunst";
  if (code == "Re" || code == "Rel") return "Religion";
  if (code == "Ch") return "Chemie";
  if (code == "Mu") return "Musik";
  if (code == "Verf") return "Verfügung";
  if (code == "Ph") return "Physik";
  if (code == "Bi" || code == "Bio") return "Biologie";
  if (code == "Po" || code == "Pk") return "Politik";
  if (code == "Ek" || code == "Geo") return "Erdkunde";
  if (code == "If" || code == "Inf") return "Informatik";
  if (code == "La" || code == "Lat") return "Latein";
  if (code == "Sn") return "Spanisch";
  if (code == "Ds") return "Darstellendes Spiel";
  if (code == "Wn" || code == "WN") return "Werte und Normen";
  if (code == "Ev" || code == "Er" || code == "EvR") return "Evangelische Religion";
  if (code == "Kr" || code == "Ka" || code == "Kath") return "Katholische Religion";
  if (code == "Pw" || code == "PW") return "Politik-Wirtschaft";
  if (code == "Nw" || code == "Nwt") return "NaWi";
  if (code == "It") return "Italienisch";
  if (code == "Ru") return "Russisch";
  if (code == "Pl") return "Philosophie";
  return code;
}

Piece parse_piece(const std::string &block) {
  Piece piece;
  piece.cancelled = has_mark(block, kCancel);
  piece.changed = has_mark(block, kChange);
  piece.moved = has_mark(block, kTeacher) || has_mark(block, kCycle);
  piece.room = has_mark(block, kRoom);
  piece.exam = has_mark(block, kExam);
  std::string line = block;
  size_t nl = line.find('\n');
  if (nl != std::string::npos) line.resize(nl);
  line = strip_marks(line);
  size_t paren = line.find(" (");
  if (paren != std::string::npos) {
    piece.code = line.substr(0, paren);
    size_t end = line.find(')', paren);
    if (end != std::string::npos) piece.orig = line.substr(paren + 2, end - (paren + 2));
  } else if (!line.empty()) {
    // A name the integration already wrote out ("Französisch") stays whole.
    // An abbreviation is one word ("Ma", "Verf").
    if (has_lower(line) && line.size() > 4) piece.code = line;
    else {
      size_t space = line.find(' ');
      piece.code = space == std::string::npos ? line : line.substr(0, space);
    }
  }
  return piece;
}

void classify(const std::string &cell, Cell &out) {
  out.subject[0] = 0;
  out.code[0] = 0;
  out.other[0] = 0;
  out.other_code[0] = 0;
  out.mark = Mark::Empty;
  Piece pieces[4];
  int count = 0;
  size_t from = 0;
  while (from <= cell.size() && count < 4) {
    size_t gap = cell.find("\n\n", from);
    std::string block = cell.substr(from, gap == std::string::npos ? std::string::npos : gap - from);
    if (!block.empty() && block.find_first_not_of(" \n") != std::string::npos) pieces[count++] = parse_piece(block);
    if (gap == std::string::npos) break;
    from = gap + 2;
  }
  if (count == 0) return;
  int live[4], dead[4], live_n = 0, dead_n = 0;
  for (int i = 0; i < count; i++) {
    if (pieces[i].cancelled) dead[dead_n++] = i;
    else live[live_n++] = i;
  }
  const Piece *shown = nullptr;
  const Piece *replaced = nullptr;
  if (live_n == 0) {
    shown = &pieces[dead[0]];
    out.mark = Mark::Cancel;
  } else if (dead_n > 0) {
    shown = &pieces[live[0]];
    replaced = &pieces[dead[0]];
    out.mark = Mark::Subject;
  } else if ((!pieces[live[0]].orig.empty() && pieces[live[0]].orig != pieces[live[0]].code) || pieces[live[0]].changed) {
    shown = &pieces[live[0]];
    out.mark = Mark::Subject;
  } else if (pieces[live[0]].moved || pieces[live[0]].room) {
    shown = &pieces[live[0]];
    out.mark = Mark::Cover;
  } else if (pieces[live[0]].exam) {
    shown = &pieces[live[0]];
    out.mark = Mark::Exam;
  } else {
    shown = &pieces[live[0]];
    out.mark = Mark::Regular;
  }
  copy_text(out.code, sizeof(out.code), shown->code);
  copy_text(out.subject, sizeof(out.subject), subject_name(shown->code));
  if (replaced != nullptr) {
    copy_text(out.other_code, sizeof(out.other_code), replaced->code);
    copy_text(out.other, sizeof(out.other), subject_name(replaced->code));
  } else if (out.mark == Mark::Subject && !shown->orig.empty()) {
    copy_text(out.other_code, sizeof(out.other_code), shown->orig);
    copy_text(out.other, sizeof(out.other), subject_name(shown->orig));
  }
}

std::string hour_label(const std::string &stunde) {
  size_t i = 0;
  while (i < stunde.size() && stunde[i] == ' ') i++;
  std::string number;
  while (i < stunde.size() && stunde[i] >= '0' && stunde[i] <= '9') number.push_back(stunde[i++]);
  std::string hm;
  size_t colon = stunde.find(':');
  if (colon != std::string::npos && colon >= 1 && colon + 2 < stunde.size() && stunde[colon + 1] >= '0' &&
      stunde[colon + 1] <= '9' && stunde[colon + 2] >= '0' && stunde[colon + 2] <= '9') {
    size_t start = colon;
    while (start > 0 && stunde[start - 1] >= '0' && stunde[start - 1] <= '9' && colon - start < 2) start--;
    hm = stunde.substr(start, colon - start + 3);
  }
  if (!number.empty() && !hm.empty()) return number + "\n" + hm;
  if (!number.empty()) return number;
  if (!hm.empty()) return hm;
  return stunde;
}

void clear_grid(Grid &grid) {
  grid.rows = 0;
  for (int row = 0; row < Grid::kRows; row++) {
    grid.hour[row][0] = 0;
    for (int day = 0; day < Grid::kDays; day++) {
      grid.cell[row][day].subject[0] = 0;
      grid.cell[row][day].code[0] = 0;
      grid.cell[row][day].other[0] = 0;
      grid.cell[row][day].other_code[0] = 0;
      grid.cell[row][day].mark = Mark::Empty;
    }
  }
}

bool useless(const std::string &blob) {
  return blob.empty() || blob == "[]" || blob == "None" || blob == "none" || blob == "null" || blob == "unknown" ||
         blob == "unavailable";
}

}  // namespace

void copy_text(char *dst, size_t dst_size, const std::string &src) {
  if (dst_size == 0) return;
  size_t written = 0;
  size_t i = 0;
  while (i < src.size()) {
    unsigned char c = static_cast<unsigned char>(src[i]);
    size_t len = 1;
    if ((c & 0x80) == 0) len = 1;
    else if ((c & 0xE0) == 0xC0) len = 2;
    else if ((c & 0xF0) == 0xE0) len = 3;
    else if ((c & 0xF8) == 0xF0) len = 4;
    else break;
    if (i + len > src.size() || written + len + 1 > dst_size) break;
    for (size_t k = 0; k < len; k++) dst[written++] = src[i + k];
    i += len;
  }
  dst[written] = 0;
}

void parse_plan(const std::string &blob, Grid &grid) {
  clear_grid(grid);
  if (useless(blob) || blob.size() > 32768) return;
  bool in_string = false;
  char quote = 0;
  int depth = 0;
  size_t start = std::string::npos;
  for (size_t i = 0; i < blob.size() && grid.rows < Grid::kRows; i++) {
    char c = blob[i];
    if (in_string) {
      if (c == '\\' && i + 1 < blob.size()) {
        i++;
        continue;
      }
      if (c == quote) in_string = false;
      continue;
    }
    if (c == '\'' || c == '"') {
      in_string = true;
      quote = c;
      continue;
    }
    if (c == '{') {
      if (depth == 0) start = i;
      depth++;
    } else if (c == '}' && depth > 0) {
      depth--;
      if (depth == 0 && start != std::string::npos) {
        std::string obj = blob.substr(start, i - start + 1);
        start = std::string::npos;
        if (is_break(obj)) continue;
        std::string stunde;
        if (!pull(obj, "Stunde", stunde)) continue;
        int row = grid.rows;
        copy_text(grid.hour[row], sizeof(grid.hour[row]), hour_label(stunde));
        for (int day = 0; day < Grid::kDays; day++) {
          std::string cell;
          if (!pull(obj, kDays[day], cell)) cell.clear();
          classify(cell, grid.cell[row][day]);
        }
        grid.rows++;
      }
    }
  }
}

Week read_week(const std::string &state) {
  Week week;
  if (state.empty() || state == "unknown" || state == "unavailable" || state == "None" || state == "none" ||
      state == "null") {
    return week;
  }
  int number = 0, year = 0, month = 0, day = 0;
  const char *kw = std::strstr(state.c_str(), "KW");
  const char *paren = std::strchr(state.c_str(), '(');
  if (kw != nullptr && std::sscanf(kw, "KW %d", &number) == 1 && paren != nullptr &&
      std::sscanf(paren, "(%d-%d-%d)", &year, &month, &day) == 3 && number > 0 && month >= 1 && month <= 12 &&
      day >= 1 && day <= 31) {
    week.kind = Week::Kind::Dated;
    week.number = number;
    week.month = month;
    week.day = day;
    return week;
  }
  week.kind = Week::Kind::Raw;
  copy_text(week.raw, sizeof(week.raw), state);
  return week;
}

void student_first_name(const char *entity_id, char *out, size_t out_size) {
  if (out_size == 0) return;
  out[0] = 0;
  if (entity_id == nullptr || entity_id[0] == 0) return;
  const char *id = entity_id;
  if (std::strncmp(id, "sensor.", 7) == 0) id += 7;
  const char *suffix = "_weekly_schedule_json";
  size_t len = std::strlen(id);
  size_t suffix_len = std::strlen(suffix);
  if (len < suffix_len || std::strcmp(id + len - suffix_len, suffix) != 0) return;
  std::string rest(id, len - suffix_len);
  const char *school = "schule_";
  if (rest.compare(0, std::strlen(school), school) == 0) rest.erase(0, std::strlen(school));
  size_t cut = rest.find('_');
  if (cut != std::string::npos) rest.resize(cut);
  if (rest.empty()) return;
  if (rest[0] >= 'a' && rest[0] <= 'z') rest[0] = static_cast<char>(rest[0] - 'a' + 'A');
  copy_text(out, out_size, rest);
}

}  // namespace schule_plan
