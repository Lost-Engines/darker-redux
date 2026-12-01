#pragma once

#include <span>
#include <vector>
#include "vectorstorm/vector/vector2.h"
#include "render/framebuffer.h"
#include "resources/font.h"

namespace darker::presentation {

class reference_map {
  std::vector<framework::render::rgba_pixel> image;
  std::vector<framework::render::rgba_pixel> canvas;
  vec2<int> image_size;
  vec2<int> window_size{320, 240};
  vec2<double> centre;
  vec2<double> cursor;
  double magnification{1};
  bool dragging{false};
  bool dirty{true};

  int text_scale() const noexcept;
  int map_height() const noexcept;
  double scale() const noexcept;
  void constrain() noexcept;

public:
  bool active{false};

  void open();
  void close() noexcept;
  void resize(int width, int height);
  void fit() noexcept;
  void zoom(double steps, vec2<double> const &anchor) noexcept;
  void zoom(double steps) noexcept;
  void pan(vec2<double> const &pixels) noexcept;
  void point(vec2<double> const &position) noexcept;
  void drag(bool pressed) noexcept;
  vec2<double> image_position(vec2<double> const &screen_position) const noexcept;
  std::span<framework::render::rgba_pixel const> draw(resources::font_resource const &font);
};

} // namespace darker::presentation
