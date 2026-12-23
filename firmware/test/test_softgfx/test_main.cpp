// softgfx::FbCanvas: the plain-framebuffer canvas the plugin draws the screen
// with. U8g2 text metrics and placement, clipping, rects and triangles.
#include <unity.h>

#include "softgfx/fb_canvas.h"
#include "ui/ui.h"

using namespace carmi;
using namespace carmi::ui;
using softgfx::FbCanvas;

namespace {

FbCanvas canvas;  // 150 KB: keep it off the stack
constexpr Color kInk = 0xFFFF;

int countInk(int x0, int y0, int x1, int y1) {  // half-open box
  int n = 0;
  for (int y = y0; y < y1; ++y)
    for (int x = x0; x < x1; ++x) n += canvas.at(x, y) != 0;
  return n;
}

int countAll() { return countInk(0, 0, FbCanvas::kWidth, FbCanvas::kHeight); }

}  // namespace

void setUp() {
  canvas.clearClip();
  canvas.fill(0);
}
void tearDown() {}

void test_font_metrics() {
  TEST_ASSERT_EQUAL(13, canvas.fontHeight(Font::Row));    // 6x13B
  TEST_ASSERT_EQUAL(8, canvas.fontHeight(Font::Small));   // 5x8
  TEST_ASSERT_EQUAL(20, canvas.fontHeight(Font::TabActive));  // 10x20
  TEST_ASSERT_EQUAL(18, canvas.textWidth("ABC", Font::Row));
  TEST_ASSERT_EQUAL(15, canvas.textWidth("ABC", Font::Small));
  TEST_ASSERT_EQUAL(0, canvas.textWidth("", Font::Row));
}

void test_text_stays_in_its_cell() {
  canvas.text(10, 20, "HW", Font::Row, kInk);
  const int inside = countInk(10, 20, 22, 33);
  TEST_ASSERT_GREATER_THAN(20, inside);
  TEST_ASSERT_EQUAL(inside, countAll());
}

void test_text_colour_and_transparent_background() {
  canvas.fillRect(0, 0, 40, 20, 0x1234);
  canvas.text(2, 2, "M", Font::Row, 0xF800);
  int red = 0, bg = 0;
  for (int y = 0; y < 20; ++y)
    for (int x = 0; x < 40; ++x) {
      red += canvas.at(x, y) == 0xF800;
      bg += canvas.at(x, y) == 0x1234;
    }
  TEST_ASSERT_GREATER_THAN(10, red);
  TEST_ASSERT_EQUAL(40 * 20, red + bg);
}

void test_capital_sits_on_the_baseline() {
  // 6x13B: the 13-row cell has its baseline under row 10; "H" fills rows 2..10
  // (checked pixel for pixel against LovyanGFX).
  canvas.text(0, 0, "H", Font::Row, kInk);
  TEST_ASSERT_EQUAL(0, countInk(0, 0, 6, 2));
  TEST_ASSERT_EQUAL(6, countInk(0, 6, 6, 7));  // the crossbar
  TEST_ASSERT_EQUAL(4, countInk(0, 10, 6, 11));
  TEST_ASSERT_EQUAL(0, countInk(0, 11, 6, 13));
}

void test_utf8_latin1_and_missing_glyphs() {
  TEST_ASSERT_EQUAL(6, canvas.textWidth("\xC3\xA9", Font::Row));  // é
  canvas.text(0, 0, "\xC3\xA9", Font::Row, kInk);
  TEST_ASSERT_GREATER_THAN(0, countAll());
  // ▲ isn't in the Latin-1 fonts: a dummy box one cell wide.
  TEST_ASSERT_EQUAL(6, canvas.textWidth("\xE2\x96\xB2", Font::Row));
}

void test_clip() {
  canvas.setClip(0, 0, 5, 5);
  canvas.fillRect(0, 0, 10, 10, kInk);
  TEST_ASSERT_EQUAL(25, countAll());
  canvas.clearClip();
  canvas.fillRect(-5, -5, 10, 10, kInk);  // off the edge is clipped, not wrapped
  TEST_ASSERT_EQUAL(25, countAll());
  canvas.fillRect(318, 238, 10, 10, kInk);
  TEST_ASSERT_EQUAL(29, countAll());
}

void test_draw_rect_is_an_outline() {
  canvas.drawRect(10, 10, 5, 4, kInk);
  TEST_ASSERT_EQUAL(2 * 5 + 2 * 2, countAll());
  TEST_ASSERT_EQUAL(0, countInk(11, 11, 14, 13));
}

void test_triangle() {
  // ▼ as draw.cpp makes it: flat top 7 wide, point 4 rows down.
  canvas.fillTriangle(0, 0, 6, 0, 3, 3, kInk);
  TEST_ASSERT_EQUAL(7, countInk(0, 0, 7, 1));
  TEST_ASSERT_EQUAL(1, countInk(0, 3, 7, 4));
  TEST_ASSERT_EQUAL(0, countInk(0, 4, 7, 5));
  // Degenerate: all on one line.
  canvas.fill(0);
  canvas.fillTriangle(0, 5, 9, 5, 4, 5, kInk);
  TEST_ASSERT_EQUAL(10, countAll());
}

void test_app_draws_the_arp_tab() {
  AppInit init;
  App app(init);
  app.draw(canvas, 0);
  TEST_ASSERT_GREATER_THAN(2000, countAll());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_font_metrics);
  RUN_TEST(test_text_stays_in_its_cell);
  RUN_TEST(test_text_colour_and_transparent_background);
  RUN_TEST(test_capital_sits_on_the_baseline);
  RUN_TEST(test_utf8_latin1_and_missing_glyphs);
  RUN_TEST(test_clip);
  RUN_TEST(test_draw_rect_is_an_outline);
  RUN_TEST(test_triangle);
  RUN_TEST(test_app_draws_the_arp_tab);
  return UNITY_END();
}
