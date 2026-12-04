# Schule-Plugin-Tessera

> The school timetable from Home Assistant, as the week or as one day.

The first view is the Stundenplan for the Wochenplan JSON sensor the Schulmanager
integration already publishes. A cell shows the subject only. A lesson that does not
happen is red. A different lesson that day is yellow.

The sensor's `plan` attribute is the current week, Monday to Friday. From Saturday
that attribute is already the next week, and the tile shows the week the sensor sends.
Hours 1 through 6 are always shown. Hour 1 starts at 07:50. A later hour stays when the
plan has it. An empty cell stays empty.

Schultermine come from the existing calendar `calendar.schule_elisa_lausch_schultermine`.
An event is drawn on the lesson hour it overlaps, such as 14:00 in hour 7. The
Schulmanager subject stays. When both are in one cell, both are shown. A cancelled
lesson stays red and a changed subject stays yellow. Recurring events come from that
calendar.

## Set up

1. In Tessera, open **Plugins** and choose **Add with a link**.
2. Paste `https://github.com/southy-j/Schule-Plugin-Tessera`.
3. Add the plugin to a screen. That builds the screen.
4. In **Layout**, place **Woche** or **Tag**.
   **Woche** is 4 by 3 cells: the hour, then Monday to Friday.
   **Tag** is 2 by 2 cells: one day, for a small screen. On Saturday and Sunday it
   shows Monday of the week the sensor already holds.
5. Elisa's sensor is already filled in:
   `sensor.schule_elisa_lausch_weekly_schedule_json`.
   Leave it to show **Stundenplan Elisa**.

There is no release yet, so Tessera installs the default branch and marks it **Test**.
A newer push shows up as an update within about an hour.

To show another student, pick that student's Wochenplan JSON sensor when you add the
plugin. The list is every sensor; the id ends in `weekly_schedule_json`. Changing the
sensor builds the screen again. The heading becomes `Stundenplan` plus the first name
from that id.

## What a cell shows

Gymnasium abbreviations are written out. `De` is Deutsch, `Ma` is Mathematik, and
`Verf` is Verfügung. A name the sensor already writes in full stays as it is. The
teacher and the room are not shown.

| What happened | Colour |
|---|---|
| The lesson does not happen | red |
| A different lesson is on that day | yellow |
| Ordinary lesson | the card |
