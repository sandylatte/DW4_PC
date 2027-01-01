#pragma once

// The party forms option (Cheats::party_forms: always on in the game, a test
// run asks for it with DW4_GAMEPLAY; off is the original game). The town's quest rewards
// (stagML11 / stagML12 treasure*.lua) give a new form to player 1 only: they
// name slot 0, and pick the form by player 1's Rookie with the most EXP. With
// the option every other joined player gets the form that same reward has for
// the player's own leading Rookie, also when player 1 already had his (the
// script then pays Bits or nothing). Nothing else of a reward changes.
#include <string_view>

namespace dw4::engine {

class Engine;

// The form a reward script gives for a leading Rookie (0..3) on a difficulty
// (0..2); -1 where the script gives no form.
int party_reward_form(std::string_view script, int difficulty, int rookie);
// The Rookie the scripts go by: the reached one with the most EXP, the first
// of equal ones, 0 without any EXP.
int leading_rookie(Engine& engine, int slot);
// The running reward script gave player 1 `species`, or found it already
// reached: the other joined players' share. Idempotent.
void grant_party_forms(Engine& engine, std::string_view script, int species);

} // namespace dw4::engine
