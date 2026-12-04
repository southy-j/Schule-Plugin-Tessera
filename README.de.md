# Schule-Plugin-Tessera

> Der Stundenplan aus Home Assistant, als Woche oder als ein Tag.

Die erste Ansicht ist der Stundenplan für den Wochenplan-JSON-Sensor, den die
Schulmanager-Integration schon in Home Assistant anlegt. Eine Zelle zeigt nur das
Fach. Fällt die Stunde aus, ist sie rot. Steht an dem Tag ein anderes Fach, ist sie
gelb.

Das Attribut `plan` ist die aktuelle Woche, Montag bis Freitag. Ab Samstag steht dort
bereits die nächste Woche. Die Kachel zeigt die Woche, die der Sensor schickt.
Die Stunden 1 bis 6 stehen immer da. Stunde 1 beginnt um 07:50. Eine spätere Stunde
bleibt, wenn der Plan sie hat. Eine leere Zelle bleibt leer.

Schultermine kommen aus dem vorhandenen Kalender `calendar.schule_elisa_lausch_schultermine`.
Ein Termin steht in der Stunde, die er überdeckt, zum Beispiel 14:00 in Stunde 7.
Das Fach aus dem Schulmanager bleibt. Stehen beide in einer Zelle, sind beide zu sehen.
Eine ausgefallene Stunde bleibt rot, ein anderes Fach bleibt gelb. Wiederkehrende
Termine liefert der Kalender selbst.

## Set up

1. In Tessera **Plugins** öffnen und **Mit einem Link hinzufügen** wählen.
2. `https://github.com/southy-j/Schule-Plugin-Tessera` einfügen.
3. Das Plugin zu einem Bildschirm hinzufügen. Dabei wird der Bildschirm gebaut.
4. Im **Layout** **Woche** oder **Tag** setzen.
   **Woche** ist 4 mal 3 Zellen: die Stunde, dann Montag bis Freitag.
   **Tag** ist 2 mal 2 Zellen: ein Tag, für ein kleines Display. Samstag und Sonntag
   zeigen den Montag der Woche, die der Sensor schon bereithält.
5. Elisas Sensor ist vorausgewählt:
   `sensor.schule_elisa_lausch_weekly_schedule_json`.
   So bleibt die Überschrift **Stundenplan Elisa**.

Es gibt noch kein Release. Tessera installiert den Standardzweig und markiert ihn
als **Test**. Ein neuerer Stand erscheint nach etwa einer Stunde als Update.

Für eine andere Schülerin den Wochenplan-JSON-Sensor beim Hinzufügen wählen.
Die Liste zeigt alle Sensoren; die Kennung endet auf `weekly_schedule_json`.
Ein anderer Sensor baut den Bildschirm neu. Die Überschrift wird `Stundenplan`
und der Vorname aus der Kennung.

## Was eine Zelle zeigt

Abkürzungen des Gymnasiums werden ausgeschrieben. `De` ist Deutsch, `Ma` ist
Mathematik, `Verf` ist Verfügung. Ein Fach, das der Sensor schon ausgeschrieben
liefert, bleibt so. Lehrkraft und Raum erscheinen nicht.

| Was passiert ist | Farbe |
|---|---|
| Die Stunde fällt aus | rot |
| An dem Tag steht ein anderes Fach | gelb |
| Normale Stunde | die Karte |
