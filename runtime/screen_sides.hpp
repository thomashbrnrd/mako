// Widescreen: which side of the screen each 2D element belongs to. Elements
// that touch form a group; a group wholly on one side stays by that edge
// (lives, map), one that crosses the middle stays there (dialogs, menus).
// Pieces of one texture that cover the whole width together are a background.
// Both come from the previous picture, as an element is drawn before its
// neighbours are known.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

class ScreenSides {
 public:
  struct Box {  // -1 to 1 across the 4:3 picture
    double left = 1, right = -1, bottom = 1, top = -1;
    void add(double x, double y) {
      left = std::min(left, x), right = std::max(right, x);
      bottom = std::min(bottom, y), top = std::max(top, y);
    }
    void add(const Box& b) { add(b.left, b.bottom), add(b.right, b.top); }
    bool covers(double scale) const {
      return left * scale < -0.98 && right * scale > 0.98;
    }
    bool touches(const Box& b) const {
      return left < b.right + kGap && b.left < right + kGap &&
             bottom < b.top + kGap && b.bottom < top + kGap;
    }
  };

  // Whether to stretch it to the wider screen: it would no longer reach both
  // edges once narrowed.
  bool background(const Box& element, uint64_t texture, double narrow) {
    if (element.covers(1)) return !element.covers(narrow);
    pieces_drawn_[texture].add(element);
    const auto pieces = pieces_.find(texture);
    return pieces != pieces_.end() && pieces->second.covers(1) &&
           !pieces->second.covers(narrow);
  }

  // -1: by the left edge, 1: by the right one, 0: in the middle.
  int side(const Box& element) {
    drawn_.push_back(element);
    for (const Box& g : groups_)
      if (g.touches(element)) return g.right < 0 ? -1 : g.left > 0 ? 1 : 0;
    return 0;
  }

  void next_picture() {
    groups_.clear();
    for (Box b : drawn_) {
      for (size_t i = 0; i < groups_.size();) {  // b may join several groups
        if (!groups_[i].touches(b)) {
          ++i;
          continue;
        }
        b.add(groups_[i]);
        groups_[i] = groups_.back(), groups_.pop_back();
        i = 0;
      }
      groups_.push_back(b);
    }
    drawn_.clear();
    pieces_.swap(pieces_drawn_);
    pieces_drawn_.clear();
  }

 private:
  static constexpr double kGap = 0.02;  // letters of a line are this close
  std::vector<Box> drawn_, groups_;
  std::unordered_map<uint64_t, Box> pieces_drawn_, pieces_;
};

// Per game: backgrounds that are 3D models, known by their texture (BP image0)
// and the vertices of their strips.
inline bool flat_scenery(const uint8_t* game_id, uint32_t image0,
                         uint32_t vertices) {
  constexpr struct {
    const char* game;
    uint32_t image0, vertices;
  } kScenery[] = {
      {"GZL", 0x00FC3F, 22},  // The Wind Waker: the cloth behind the menus
  };
  for (const auto& s : kScenery)
    if (image0 == s.image0 && vertices == s.vertices)
      return !std::memcmp(game_id, s.game, 3);
  return false;
}
