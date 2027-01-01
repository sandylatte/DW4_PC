#pragma once

#include "subwnd_windows.hpp"

namespace dw4::engine::subwnd {

std::unique_ptr<Window> make_hole_window(bool lobby);
// The Shop Keeper's rows for the bank alone: its items or its Bits.
std::unique_ptr<Window> make_bank_window(bool bits);

} // namespace dw4::engine::subwnd
