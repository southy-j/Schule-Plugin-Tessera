# Changelog

## 0.1.1 - 2026-12-04

- Woche and Tag always show lesson hours 1 through 6. Hour 1 starts at 07:50. A later hour stays when the plan has it. An empty cell stays empty.
- Schultermine from `calendar.schule_elisa_lausch_schultermine` are drawn on the hour they overlap. The lesson stays, and the event title is shown with it. A cancelled lesson stays red and a changed subject stays yellow.

## 0.1.0 - 2026-12-04

- Woche is a 4 by 3 timetable: the hour, then Monday to Friday, subject only.
- A lesson that does not happen is red. A different lesson that day is yellow.
- Tag is a 2 by 2 tile for one day, for a small screen.
- Elisa's Wochenplan sensor is the default. Verf is Verfügung.
