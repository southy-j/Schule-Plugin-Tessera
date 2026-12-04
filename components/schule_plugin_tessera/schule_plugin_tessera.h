#pragma once

#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "plan.h"

#include <string>

namespace esphome::schule_plugin_tessera {

// The plugin. Both timetable tiles read the Wochenplan sensor chosen when the plugin was added.
class SchulePluginTessera : public Component, public tessera::Plugin {
 public:
  void setup() override;
  void on_ready() override;
  void on_interval(uint32_t now_ms) override;
  void on_message(JsonObjectConst message) override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_week(text_sensor::TextSensor *sensor) { week_ = sensor; }
  void set_plan(text_sensor::TextSensor *sensor) { plan_ = sensor; }
  void set_schedule(const std::string &entity_id);

  text_sensor::TextSensor *week() const { return week_; }
  text_sensor::TextSensor *plan() const { return plan_; }
  const char *schedule() const { return schedule_; }
  const schule_plan::Term *terms() const { return terms_; }
  int term_count() const { return term_count_; }
  uint32_t terms_mark() const { return terms_mark_; }

 private:
  void ask_terms();
  void take_terms(JsonVariantConst events);

  text_sensor::TextSensor *week_{};
  text_sensor::TextSensor *plan_{};
  char schedule_[128]{};
  schule_plan::Term terms_[24]{};
  int term_count_ = 0;
  uint32_t terms_mark_ = 0;
  uint32_t asked_ = 0;
  uint32_t asked_ticks_ = 0;
  uint32_t wait_ = 0;
  std::string week_seen_;
};

}  // namespace esphome::schule_plugin_tessera
