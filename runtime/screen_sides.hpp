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

  // A 3D view is drawn: what comes next is on top of it.
  void scene() { scene_ = true; }

  // Whether to stretch it to the wider screen: it would no longer reach both
  // edges once narrowed.
  bool background(const Box& element, uint64_t texture, double narrow) {
    if (!scene_) behind_drawn_[texture].push_back(element);
    if (element.covers(1)) return !element.covers(narrow);
    pieces_drawn_[texture].push_back(element);
    const auto pieces = pieces_.find(texture);
    if (pieces == pieces_.end()) return false;
    for (const Box& g : pieces->second)
      if (g.touches(element)) return g.covers(1) && !g.covers(narrow);
    return false;
  }

  // -1: by the left edge, 1: by the right one, 0: in the middle.
  int side(const Box& element) {
    drawn_.push_back(element);
    if (element.right <= -1) return -1;  // out of view, where it must stay
    if (element.left >= 1) return 1;
    if (menu_) return 0;
    for (const Box& g : groups_)
      if (g.touches(element)) return g.right < 0 ? -1 : g.left > 0 ? 1 : 0;
    return 0;
  }

  // The edge, if a tall piece of the middle group goes past only that one: the
  // border of a mask (a telescope). It follows the screen, the rest the middle.
  double border(const Box& element) const {
    const bool left = element.left < -0.98, right = element.right > 0.98;
    if (menu_ || left == right || element.top - element.bottom < 1) return 0;
    return left ? element.left : element.right;
  }

  void next_picture() {
    groups_ = grouped(drawn_);
    drawn_.clear();
    pieces_.clear();
    for (const auto& [texture, boxes] : pieces_drawn_)
      pieces_[texture] = grouped(boxes);
    pieces_drawn_.clear();
    menu_ = !scene_;
    for (const auto& [texture, boxes] : behind_drawn_)
      for (const Box& g : grouped(boxes))
        menu_ |= texture && g.covers(1) && g.bottom < -0.9 && g.top > 0.9;
    behind_drawn_.clear();
    scene_ = false;
  }

 private:
  static constexpr double kGap = 0.02;  // letters of a line are this close

  // Those that touch, together.
  static std::vector<Box> grouped(const std::vector<Box>& boxes) {
    std::vector<Box> groups;
    for (Box b : boxes) {
      for (size_t i = 0; i < groups.size();) {  // b may join several groups
        if (!groups[i].touches(b)) {
          ++i;
          continue;
        }
        b.add(groups[i]);
        groups[i] = groups.back(), groups.pop_back();
        i = 0;
      }
      groups.push_back(b);
    }
    return groups;
  }

  using Pieces = std::unordered_map<uint64_t, std::vector<Box>>;
  std::vector<Box> drawn_, groups_;
  Pieces pieces_drawn_, pieces_, behind_drawn_;
  bool scene_ = false;  // a 3D view was drawn in this picture
  bool menu_ = false;   // the picture began with a 2D background, or is only
                        // 2D: a menu, whose columns and words stay together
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

// Per game: 2D labels that point at something in the 3D view, and so stay with
// it instead of going to an edge. They are drawn right after it.
inline bool world_label(const uint8_t* game_id, uint32_t image0) {
  return !std::memcmp(game_id, "GM4", 3) && image0 == 0x20FC3F;  // P1 to P4
}
