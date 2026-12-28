#pragma once
#include "esphome/components/smart_display/plugin_api.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/component.h"
#include "shot.h"

namespace esphome::shot_timer {

class ShotTile;

class ShotTimer : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_interval(uint32_t now_ms) override;

  void set_start(text_sensor::TextSensor *sensor) { start_ = sensor; }
  void set_wake(switch_::Switch *sw) { wake_ = sw; }

  const Shot &shot() const { return shot_; }
  void join(ShotTile *tile) { tiles_.push_back(tile); }
  void leave(ShotTile *tile);

 private:
  void heard(const std::string &state);
  void paint();

  text_sensor::TextSensor *start_{};
  switch_::Switch *wake_{};
  Shot shot_;
  tessera::List<ShotTile *> tiles_;   // the cards there are now
};

}  // namespace esphome::shot_timer
