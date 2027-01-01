#pragma once

#include "subwnd_windows.hpp"

namespace dw4::engine::subwnd {

// The Shop Keeper's list (shop_keeper.hpp), the cursor on `row`.
std::unique_ptr<Window> make_shops_window(int row);

} // namespace dw4::engine::subwnd
