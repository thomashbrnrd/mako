// When each picture reached the screen, as macOS reports it. The time between
// two frames of the game is no measure of that: the pictures waiting for the
// screen hide its irregularities.
#import <QuartzCore/CAMetalLayer.h>
#include <objc/runtime.h>

#include <cstdio>

#include "render.hpp"

namespace {
using NextDrawable = id (*)(id, SEL);
NextDrawable g_next_drawable;
std::FILE* g_file;
double g_last;

id next_drawable(id self, SEL selector) {
  id<CAMetalDrawable> drawable = g_next_drawable(self, selector);
  [drawable addPresentedHandler:^(id<MTLDrawable> shown) {
    if (shown.presentedTime == 0) return;  // never reached the screen
    if (g_last) std::fprintf(g_file, "%.3f\n", (shown.presentedTime - g_last) * 1000);
    g_last = shown.presentedTime;
  }];
  return drawable;
}
}  // namespace

void log_shown_times(const char* path) {
  if (!(g_file = std::fopen(path, "w"))) return;
  std::setvbuf(g_file, nullptr, _IOLBF, 0);
  Method method = class_getInstanceMethod([CAMetalLayer class], @selector(nextDrawable));
  g_next_drawable = reinterpret_cast<NextDrawable>(method_getImplementation(method));
  method_setImplementation(method, reinterpret_cast<IMP>(next_drawable));
}
