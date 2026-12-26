// What Mako reads on the internet.
#pragma once

#include <functional>
#include <string>

// Empty after a failure. The caller hears how far it is, from 0 to 1, and goes on by answering true.
std::string fetch(const std::string& address, const std::function<bool(double)>& progress = {});
