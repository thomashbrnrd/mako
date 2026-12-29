// Widescreen: where the 2D elements of a picture go (screen_sides.hpp).
#include <cstdio>

#include "screen_sides.hpp"

namespace {

using Box = ScreenSides::Box;

int g_failures = 0;

void check(const char* what, double got, double wanted) {
  if (got == wanted) return;
  std::printf("FAIL %s: %g, not %g\n", what, got, wanted);
  ++g_failures;
}

}  // namespace

int main() {
  constexpr double kNarrow = 0.75;
  const Box screen{-1, 1, -1, 1}, title{-1, 1, 0.6, 0.8};
  const Box left{-0.9, -0.5, 0.5, 0.9}, right{0.5, 0.9, 0.5, 0.9};
  const Box hidden{-1.4, -1, 0, 0.2}, corner{-1, -0.5, 0.6, 0.8},
      opposite{0.5, 1, -0.8, -0.6};

  // Over a 3D view: counters go to their edge.
  ScreenSides game;
  for (int picture = 0; picture < 2; ++picture) {
    game.background(screen, 0, kNarrow);  // clears the screen, no texture
    game.scene();
    const int at_left = game.side(left), at_right = game.side(right);
    if (picture == 1) {
      check("left counter", at_left, -1);
      check("right counter", at_right, 1);
    }
    game.next_picture();
  }

  // A telescope: columns around a circle, all touching.
  const Box column{-1.01, -0.6, -0.8, 0.8}, circle{-0.6, 0.6, -0.8, 0.8},
      other_column{0.6, 0.9999, -0.8, 0.8};
  ScreenSides mask;
  for (int picture = 0; picture < 2; ++picture) {
    mask.scene();
    mask.side(circle), mask.side(other_column);
    check("mask stays together", mask.side(column), 0);
    check("left border", mask.border(column), -1.01);
    check("right border", mask.border(other_column), 0.9999);
    check("circle", mask.border(circle), 0);
    check("whole screen", mask.border(screen), 0);
    check("corner over a view", mask.border(corner), 0);
    mask.next_picture();
  }

  // Over a 2D background: a menu, whose columns stay together.
  ScreenSides menu;
  for (int picture = 0; picture < 2; ++picture) {
    check("background", menu.background(screen, 1, kNarrow), 1);
    check("title across", menu.background(title, 2, kNarrow), 1);
    // One texture, but apart: together they do not cover the width.
    check("corner", menu.background(corner, 3, kNarrow), 0);
    check("opposite corner", menu.background(opposite, 3, kNarrow), 0);
    const int column = menu.side(left);
    if (picture == 1) check("menu column", column, 0);
    check("menu border", menu.border({-1, -0.6, -1, 1}), picture ? 0 : -1);
    check("out of view", menu.side(hidden), -1);
    menu.next_picture();
  }

  // Only text (Pokemon XD's warnings): the words of a line stay together.
  ScreenSides text;
  for (int picture = 0; picture < 2; ++picture) {
    const int word = text.side(left);
    if (picture == 1) check("word", word, 0);
    text.next_picture();
  }
  return g_failures != 0;
}
