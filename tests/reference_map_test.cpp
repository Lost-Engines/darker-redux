#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cstddef>
#include <vector>
#include "presentation/reference_map.h"
#include "presentation/reference_map_data.h"

TEST_CASE("The bundled city map decodes and fits without relying on a game install", "[map]") {
  auto const jpeg{darker::presentation::reference_map_data()};
  REQUIRE(jpeg.size() == 1669807);
  CHECK(jpeg[0] == 0xff);
  CHECK(jpeg[1] == 0xd8);
  darker::presentation::reference_map map;
  map.resize(1000, 800);
  map.open();
  REQUIRE(map.active);
  // The image is 2000 x 1409; the 1000px window fits it at half size.
  auto const centre{map.image_position({500, 364})};                           // 800px minus the 72px footer, halved.
  CHECK(centre.x == Catch::Approx(1000));
  CHECK(centre.y == Catch::Approx(704.5));
  CHECK(map.image_position({1000, 364}).x == Catch::Approx(2000));
  // Empty glyphs are sufficient to exercise the complete RGB map surface without retail font data.
  darker::resources::font_resource const font{std::vector<std::byte>(16000)};
  auto const pixels{map.draw(font)};
  REQUIRE(pixels.size() == 1000 * 800);
  CHECK(std::ranges::all_of(pixels, [](auto const &pixel){ return pixel.a == 255; }));
  CHECK(std::ranges::any_of(pixels, [](auto const &pixel){ return pixel.r > 180; }));
  map.resize(0, 0);
  CHECK(map.draw(font).size() == pixels.size());
  map.close();
  CHECK_FALSE(map.active);
}

TEST_CASE("Map zoom keeps the pointed location and panning stays within the paper", "[map]") {
  darker::presentation::reference_map map;
  map.open();
  map.resize(1000, 800);
  vec2<double> const anchor{600, 400};
  auto const before{map.image_position(anchor)};
  map.zoom(4, anchor);
  auto const after{map.image_position(anchor)};
  CHECK(after.x == Catch::Approx(before.x));
  CHECK(after.y == Catch::Approx(before.y));
  map.pan({1e6, 1e6});
  CHECK(map.image_position({1000, 728}).x == Catch::Approx(2000));
  CHECK(map.image_position({1000, 728}).y == Catch::Approx(1409));
  map.pan({-1e6, -1e6});
  CHECK(map.image_position({0, 0}).x == Catch::Approx(0).margin(1e-8));
  CHECK(map.image_position({0, 0}).y == Catch::Approx(0).margin(1e-8));
  map.fit();
  CHECK(map.image_position({500, 364}).x == Catch::Approx(1000));
  CHECK(map.image_position({500, 364}).y == Catch::Approx(704.5));
  map.zoom(-100);
  CHECK(map.image_position({1000, 364}).x == Catch::Approx(2000));
}

TEST_CASE("Map dragging ends on close and zoomed locations survive reopening", "[map]") {
  darker::presentation::reference_map map;
  map.open();
  map.zoom(4);
  auto const before{map.image_position({160, 108})};
  map.point({100, 100});
  map.drag(true);
  map.point({120, 100});
  auto const moved{map.image_position({160, 108})};
  CHECK(moved.x < before.x);
  CHECK(moved.y == before.y);
  map.close();
  map.open();
  map.point({200, 200});
  CHECK(map.image_position({160, 108}).x == moved.x);
  map.resize(1920, 1080);
  map.fit();
  CHECK(map.image_position({960, 492}).x == Catch::Approx(1000));
  CHECK(map.image_position({960, 492}).y == Catch::Approx(704.5));
}
