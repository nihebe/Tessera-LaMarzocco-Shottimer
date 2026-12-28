#include "shot_timer.h"
#include <algorithm>
#include <string>

namespace esphome::shot_timer {

using tessera::Font;
namespace ui = tessera::ui;

// The seconds, as large as the tile takes them, and under them whether they run.
class ShotTile : public tessera::Tile {
 public:
  explicit ShotTile(ShotTimer *plugin) : plugin_(plugin) { plugin_->join(this); }
  ~ShotTile() override { plugin_->leave(this); }

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    number_ = ui::label(c.parent, Font::VALUE, theme::INK);
    unit_ = ui::label(c.parent, Font::TITLE, theme::MUTED);
    words_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_style_text_align(words_, LV_TEXT_ALIGN_CENTER, 0);
    ui::set_text(unit_, "s");
  }

  void on_tick(uint32_t epoch) override { paint(epoch); }

  void on_theme() override {
    ui::set_color(number_, theme::INK);
    ui::set_color(unit_, theme::MUTED);
    shown_ = NOTHING;
    paint(tessera::epoch());
  }

  void paint(uint32_t epoch) {
    if (!number_) return;
    const int seconds = plugin_->shot().seconds(epoch);
    const bool running = plugin_->shot().running(epoch);
    if (seconds == shown_ && running == ran_) return;
    shown_ = seconds;
    ran_ = running;

    const std::string text = seconds < 0 ? "-" : std::to_string(seconds);
    ui::set_text(words_, plugin_->text(running ? "running" : seconds < 0 ? "ready" : "last"));
    ui::set_tone(words_, running ? tessera::Tone::GOOD : tessera::Tone::NORMAL, theme::MUTED);

    // The largest digits there is room for, measured for two of them so nothing jumps from 9 to 10.
    const std::string room = text.size() < 2 ? "88" : std::string(text.size(), '8');
    const int gap = ui::mm(1), unit_w = ui::text_width("s", Font::TITLE), words_h = ui::line_height(Font::BODY);
    // Digits have nothing under their line, so the words come close under it.
    const auto foot = [](Font f) { return ui::line_height(f) - ui::font(f)->base_line; };
    Font face = Font::HEADLINE;
    for (Font f : {Font::DIGITS_PAGE, Font::DIGITS_LARGE, Font::DIGITS, Font::VALUE, Font::HEADLINE}) {
      if (!ui::covers(text, f)) continue;
      face = f;
      if (ui::text_width(room, f) + 2 * (gap + unit_w) <= width_ && foot(f) + gap + words_h <= height_) break;
    }
    const int number_h = foot(face) + gap, number_w = ui::text_width(text, face);
    const int top = std::max(0, (height_ - number_h - words_h) / 2), left = (width_ - number_w) / 2;
    ui::set_font(number_, face);
    ui::set_text(number_, text);
    lv_obj_set_pos(number_, left, top);
    lv_obj_set_size(number_, number_w, ui::line_height(face));
    // The unit on the digits' own line, beside them.
    const int unit_h = ui::line_height(Font::TITLE);
    lv_obj_set_pos(unit_, left + number_w + gap, top + foot(face) - foot(Font::TITLE));
    lv_obj_set_size(unit_, unit_w, unit_h);
    if (seconds < 0) lv_obj_add_flag(unit_, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(unit_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(words_, 0, top + number_h);
    lv_obj_set_size(words_, width_, words_h);
  }

 private:
  static constexpr int NOTHING = -2;
  ShotTimer *plugin_;
  int width_ = 0, height_ = 0, shown_ = NOTHING;
  bool ran_ = false;
  lv_obj_t *number_{}, *unit_{}, *words_{};
};

void ShotTimer::setup() {
  add_tile("shot", [this]() { return new ShotTile(this); });
  start_->add_on_state_callback([this](const std::string &state) { heard(state); });
  if (start_->has_state()) heard(start_->state);
}

void ShotTimer::heard(const std::string &state) {
  if (shot_.hear(state, tessera::epoch()) && wake_->state) tessera::wake(this);
  paint();
}

// Four times a second, so a new second shows within a quarter of one. A tile that has nothing new does nothing.
void ShotTimer::on_interval(uint32_t now_ms) {
  if (shot_.running(tessera::epoch())) paint();
}

void ShotTimer::paint() {
  const uint32_t now = tessera::epoch();
  for (auto *tile : tiles_) tile->paint(now);
}

void ShotTimer::leave(ShotTile *tile) { tiles_.erase(std::remove(tiles_.begin(), tiles_.end(), tile), tiles_.end()); }

}  // namespace esphome::shot_timer
