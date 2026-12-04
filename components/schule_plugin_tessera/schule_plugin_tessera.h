#pragma once

#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::schule_plugin_tessera {

// The plugin. Both timetable tiles read the Wochenplan sensor chosen when the plugin was added.
class SchulePluginTessera : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_week(text_sensor::TextSensor *sensor) { week_ = sensor; }
  void set_plan(text_sensor::TextSensor *sensor) { plan_ = sensor; }
  void set_schedule(const std::string &entity_id);

  text_sensor::TextSensor *week() const { return week_; }
  text_sensor::TextSensor *plan() const { return plan_; }
  const char *schedule() const { return schedule_; }

 private:
  text_sensor::TextSensor *week_{};
  text_sensor::TextSensor *plan_{};
  char schedule_[128]{};
};

}  // namespace esphome::schule_plugin_tessera
