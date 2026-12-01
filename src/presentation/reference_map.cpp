#include "presentation/reference_map.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <stb_image.h>
#include "graphics/font.h"
#include "presentation/reference_map_data.h"

namespace darker::presentation {

int reference_map::text_scale() const noexcept {
  return std::clamp(std::min(window_size.x / 320, window_size.y / 240), 1, 4);
}

int reference_map::map_height() const noexcept {
  int constexpr footer_rows{24};
  return std::max(1, window_size.y - footer_rows * text_scale());
}

double reference_map::scale() const noexcept {
  return magnification * std::min(static_cast<double>(window_size.x) / image_size.x,
    static_cast<double>(map_height()) / image_size.y);
}

void reference_map::open() {
  /// Decode once, on first use; the reference map remains available without any external files
  if(image.empty()) {
    auto const bytes{reference_map_data()};
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> const decoded{
      stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &image_size.x, &image_size.y, nullptr, STBI_rgb_alpha),
      stbi_image_free};
    if(!decoded) throw std::runtime_error{"Cannot decode the bundled city reference map"};
    image.resize(static_cast<size_t>(image_size.x) * image_size.y);
    for(size_t i{0}; i < image.size(); ++i) {
      auto const *pixel{decoded.get() + i * 4};
      image[i] = {pixel[0], pixel[1], pixel[2], pixel[3]};
    }
    fit();
  }
  active = true;
  dragging = false;
}

void reference_map::close() noexcept {
  active = false;
  dragging = false;
}

void reference_map::resize(int const width, int const height) {
  /// A minimised window keeps the last usable layout, including its current zoom and location
  if(width <= 0 || height <= 0 || (window_size.x == width && window_size.y == height)) return;
  window_size = {width, height};
  dragging = false;
  constrain();
}

void reference_map::fit() noexcept {
  magnification = 1;
  centre = {image_size.x / 2.0, image_size.y / 2.0};
  dragging = false;
  dirty = true;
}

void reference_map::constrain() noexcept {
  /// Centre undersized axes and prevent panning past the paper on enlarged axes
  if(image.empty()) return;
  auto const half_visible{vec2<double>{window_size.x / 2.0, map_height() / 2.0} / scale()};
  double const margin_x{std::min(image_size.x / 2.0, half_visible.x)};
  double const margin_y{std::min(image_size.y / 2.0, half_visible.y)};
  centre.x = std::clamp(centre.x, margin_x, image_size.x - margin_x);
  centre.y = std::clamp(centre.y, margin_y, image_size.y - margin_y);
  dirty = true;
}

vec2<double> reference_map::image_position(vec2<double> const &screen_position) const noexcept {
  return centre + (screen_position - vec2<double>{window_size.x / 2.0, map_height() / 2.0}) / scale();
}

void reference_map::zoom(double const steps, vec2<double> const &anchor) noexcept {
  if(image.empty()) return;
  double constexpr zoom_step{1.25};
  double constexpr maximum_magnification{16};
  auto const before{image_position(anchor)};
  magnification = std::clamp(magnification * std::pow(zoom_step, std::clamp(steps, -16.0, 16.0)), 1.0, maximum_magnification);
  centre += before - image_position(anchor);
  constrain();
}

void reference_map::zoom(double const steps) noexcept {
  zoom(steps, {window_size.x / 2.0, map_height() / 2.0});
}

void reference_map::pan(vec2<double> const &pixels) noexcept {
  if(image.empty()) return;
  centre += pixels / scale();
  constrain();
}

void reference_map::point(vec2<double> const &position) noexcept {
  if(dragging) pan(cursor - position);
  cursor = position;
}

void reference_map::drag(bool const pressed) noexcept {
  dragging = pressed && cursor.y >= 0 && cursor.y < map_height();
}

std::span<framework::render::rgba_pixel const> reference_map::draw(resources::font_resource const &font) {
  /// Keep labels sharp when enlarged, and render the map at window resolution independently of the game
  if(image.empty()) return {};
  if(!dirty) return canvas;
  canvas.resize(static_cast<size_t>(window_size.x) * window_size.y);
  std::ranges::fill(canvas, framework::render::rgba_pixel{18, 16, 24});
  double const pixel_scale{scale()};
  auto const origin{image_position({0.5, 0.5})};
  for(int y{0}; y < map_height(); ++y) {
    int const source_y{static_cast<int>(std::floor(origin.y + y / pixel_scale))};
    if(source_y < 0 || source_y >= image_size.y) continue;
    for(int x{0}; x < window_size.x; ++x) {
      int const source_x{static_cast<int>(std::floor(origin.x + x / pixel_scale))};
      if(source_x < 0 || source_x >= image_size.x) continue;
      canvas[static_cast<size_t>(y) * window_size.x + x] = image[static_cast<size_t>(source_y) * image_size.x + source_x];
    }
  }
  framework::render::indexed_cockpit_framebuffer ink{};
  auto const text{[&](std::string_view const value, int16_t const y){
    graphics::draw_text(ink, font, resources::font_face::interface, std::as_bytes(std::span{value}), {3, y}, {
      .ink{1},
      .edge{0}
    });
  }};
  text("DELPHI CITY MAP - PAUSED     F12 / Esc: close", 3);
  text("Wheel / +/-: zoom   Drag / arrows: pan   Home: fit", 13);
  int const factor{text_scale()};
  int const left{std::max(0, (window_size.x - 320 * factor) / 2)};
  for(int y{map_height()}; y < window_size.y; ++y) {
    for(int x{left}; x < std::min(window_size.x, left + 320 * factor); ++x) {
      auto const code{ink.pixels[static_cast<unsigned int>((y - map_height()) / factor * 320 + (x - left) / factor)]};
      if(code) canvas[static_cast<size_t>(y) * window_size.x + x] = {238, 220, 184};
    }
  }
  dirty = false;
  return canvas;
}

} // namespace darker::presentation
