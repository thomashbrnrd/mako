// When each picture reached the screen, as macOS reports it. The time between
// two frames of the game is no measure of that: the pictures waiting for the
// screen hide its irregularities.
#import <QuartzCore/CAMetalLayer.h>
#include <objc/runtime.h>

#include <algorithm>
#include <cstdio>
#include <vector>

#include "hw.hpp"
#include "render.hpp"

namespace {
using NextDrawable = id (*)(id, SEL);
NextDrawable g_next_drawable;
std::FILE* g_file;
double g_last;

// Our clock and the screen's may tick almost together: a picture then comes now
// just before a refresh, now just after, and at 60 Hz the motion is uneven. Two
// pictures cut short by a whole refresh in two seconds: our clock moves away.
void keep_even(double ms) {
  static std::vector<double> window;
  static double total = 0;
  window.push_back(ms);
  if ((total += ms) < 2000) return;
  const auto middle = window.begin() + window.size() / 2;
  std::nth_element(window.begin(), middle, window.end());
  const double brief = *middle - 12;  // a refresh at 60 Hz is 16.7 ms
  if (std::count_if(window.begin(), window.end(), [&](double t) { return t < brief; }) > 1)
    Hardware::shift_clock();
  window.clear();
  total = 0;
}

id next_drawable(id self, SEL selector) {
  id<CAMetalDrawable> drawable = g_next_drawable(self, selector);
  [drawable addPresentedHandler:^(id<MTLDrawable> shown) {
    if (shown.presentedTime == 0) return;  // never reached the screen
    if (g_last) {
      const double ms = (shown.presentedTime - g_last) * 1000;
      if (g_file) std::fprintf(g_file, "%.3f\n", ms);
      keep_even(ms);
    }
    g_last = shown.presentedTime;
  }];
  return drawable;
}
}  // namespace

void watch_shown_times(const char* path) {
  if (path && (g_file = std::fopen(path, "w"))) std::setvbuf(g_file, nullptr, _IOLBF, 0);
  Method method = class_getInstanceMethod([CAMetalLayer class], @selector(nextDrawable));
  g_next_drawable = reinterpret_cast<NextDrawable>(method_getImplementation(method));
  method_setImplementation(method, reinterpret_cast<IMP>(next_drawable));
}
