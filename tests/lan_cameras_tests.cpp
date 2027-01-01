// This fork's LAN games with a camera for every player (Engine::lan_cameras):
// nobody is held back, an area is left together, a lobby trip is one player's.
// Needs the game data (argument 1 or DW4_TEST_DATA).
#include "comfort_rig.hpp"

#include "dw4/engine/lobby_travel.hpp"
#include "dw4/engine/security_hole.hpp"

#include <cstdio>

using namespace comfort;
using namespace dw4::engine;

namespace {

std::array<float, 16> view_of(Rig& rig, int slot) {
    FrameCamera camera;
    rig.engine->get<CameraManager>()->frame_camera(*rig.engine, camera, slot);
    std::array<float, 16> out{};
    std::copy(camera.view.m.begin(), camera.view.m.end(), out.begin());
    return out;
}
void put(Rig& rig, int slot, const Vec3f& at) {
    Packet packet;
    packet.vectors = {at, Vec3f{0, 0, 0}};
    rig.engine->messenger().send(*rig.engine, "PLAYER", rig.player(slot).digimon, slot, "MOVETRANS", packet);
}
bool told(Rig& rig, int slot) {
    return std::any_of(rig.events.begin(), rig.events.end(), [&](const PortEvent& e) { return e.kind == PortEvent::Kind::party_apart && e.slot == slot; });
}
void open_story(Rig& rig) {
    auto& flags = rig.engine->flags();
    flags.clear();
    for (const int flag : {4, 321, 501, 502}) flags[flag] = 1;
    rig.sys().gate_stage_name = "GateOff";
}
// The window's line of a place, chosen with the pad.
void choose(Rig& rig, int slot, travel::Part part, std::string_view name) {
    const auto list = travel::open_places(*rig.engine, part);
    const auto found = std::find_if(list.begin(), list.end(), [&](const auto* p) { return name == p->name; });
    if (!check(found != list.end(), std::string(name) + " is offered")) return;
    const int first = hole::lobby_available(*rig.engine) ? 1 : 0;
    for (int i = 0; i < first + int(found - list.begin()); ++i) rig.press(b::down, 15, false, slot);
    rig.press(b::a, 0, false, slot);
}

void field(const std::filesystem::path& data) {
    Rig rig(data, "lan_cameras_field", 2);
    rig.engine->set_lan_session(true);
    if (!check(rig.enter("dng102b1", 0), "field: starts")) return;
    auto& engine = *rig.engine;
    check(engine.lan_cameras() && engine.player_cameras() == 3 && engine.online().leash_off && !engine.online_shared() && !engine.online().enabled,
          "field: two cameras, no leash, and no online group");
    check(engine.party_together(0) && engine.party_together(1), "field: together at the start");
    const auto still = view_of(rig, 0);
    // Player 2 walks off, player 1 stands.
    const auto from = rig.position(1), other = rig.position(0);
    float far = 0;
    for (int heading = 0; heading < 8 && far < 160; ++heading)
        for (int i = 0; i < 240 && far < 160; ++i) {
            auto pads = rig.pads();
            pads[1].left = {std::sin(float(heading) * 0.785398f), std::cos(float(heading) * 0.785398f)};
            rig.step(pads);
            far = std::max(far, flat(rig.position(1), other));
        }
    check(far > 120, "field: player 2 walks farther than the leash let him (" + std::to_string(far) + ")");
    check(flat(rig.position(0), other) < 1 && view_of(rig, 0) == still, "field: player 1's camera stands with him");
    check(view_of(rig, 1) != still && flat(rig.position(1), from) > 0, "field: player 2's camera went along");
    if (far > 120) {
        check(!engine.party_together(0), "field: apart");
        // The Gate Disk of one takes nobody home while the other is far away.
        engine.report_party_apart(1);
        rig.step();
        check(told(rig, 1), "field: the host is told who wanted to leave");
    }
    // The way out: alone it stays shut, with both it asks.
    const auto mats = engine.get<MatCtrlManager>()->mat_boxes();
    const auto exit = std::find_if(mats.begin(), mats.end(), [&](const auto& mat) { return engine.script_mentions(mat.name + ".lua", "funcStageChange"); });
    if (!check(exit != mats.end(), "field: an exit")) return;
    const Vec3f middle{(exit->min.x + exit->max.x) / 2, rig.position(0).y, (exit->min.z + exit->max.z) / 2};
    rig.settle(600);
    put(rig, 0, {middle.x + 300, rig.position(0).y, middle.z});
    rig.idle(3);
    put(rig, 1, middle);
    bool asked = false, notice = false;
    for (int i = 0; i < 40; ++i) {
        rig.step();
        notice = notice || told(rig, 1);
        asked = asked || engine.demo().running();
    }
    check(notice && !asked, "field: one player on the exit: no question, but a notice");
    put(rig, 0, middle);
    for (int i = 0; i < 40; ++i) {
        rig.step();
        asked = asked || engine.demo().running();
    }
    check(asked, "field: both on the exit: the game asks");
}

void left_behind(const std::filesystem::path& data) {
    Rig rig(data, "lan_cameras_left", 2);
    rig.engine->set_lan_session(true);
    if (!check(rig.enter("dng102b1", 0), "left: starts")) return;
    rig.engine->lan_players_left(1);
    rig.step();
    check(rig.engine->player_cameras() == 1 && rig.engine->online().leash_off, "left: the player who stays keeps his camera and is not held");
    const auto mats = rig.engine->get<MatCtrlManager>()->mat_boxes();
    const auto exit = std::find_if(mats.begin(), mats.end(), [&](const auto& mat) { return rig.engine->script_mentions(mat.name + ".lua", "funcStageChange"); });
    if (exit == mats.end()) return;
    put(rig, 0, {(exit->min.x + exit->max.x) / 2, rig.position(0).y, (exit->min.z + exit->max.z) / 2});
    bool asked = false;
    for (int i = 0; i < 40; ++i) {
        rig.step();
        asked = asked || rig.engine->demo().running();
    }
    check(asked, "left: the exit does not wait for the one who is gone");
}

void lobby(const std::filesystem::path& data) {
    Rig rig(data, "lan_cameras_lobby", 2);
    rig.engine->set_lan_session(true);
    open_story(rig);
    if (!check(rig.enter("stagml12", 0), "lobby: the Central Area")) return;
    auto& engine = *rig.engine;
    const auto stood = rig.position(0);
    const auto view = view_of(rig, 0);
    engine.set_view_slot(0);
    // Player 2 travels to the Bank Keeper, player 1 stays and can walk meanwhile.
    rig.press(b::down, 60, true, 1);
    if (!check(rig.window(), "lobby: player 2 opens the window")) return;
    choose(rig, 1, travel::Part::central, "Bank Keeper");
    bool free = true, black = false, hidden = true;
    int trip = 0;
    for (int i = 0; i < 400 && (trip == 0 || engine.demo().running()); ++i) {
        rig.step();
        if (!engine.demo().running()) continue;
        ++trip;
        free = free && rig.model(0)->control_enabled && engine.pad_input_enabled();
        const auto* fade = engine.get<ModelCtrlManager>()->find("i_fadewn01", 0);
        if (fade && fade->generated && fade->node) {
            black = true;
            std::vector<const Node*> out;
            engine.picture_hidden_roots(out);
            hidden = hidden && std::find(out.begin(), out.end(), fade->node) != out.end();
        }
    }
    rig.settle(600);
    check(trip > 0 && free, "lobby: player 1 keeps his control during the trip");
    check(black && hidden, "lobby: the black is not in player 1's picture");
    const auto* bank = travel::place_of(travel::kFirstPoint + 21);
    check(bank && flat(rig.position(1), bank->spots[0].position) < 7, "lobby: player 2 stands at the Bank Keeper");
    check(flat(rig.position(0), stood) < 1 && view_of(rig, 0) == view, "lobby: player 1 and his camera stayed");
    check(view_of(rig, 1) != view, "lobby: player 2's camera is at the Bank Keeper");
    check(!engine.party_together(1), "lobby: apart");
    // Into another part only together.
    rig.press(b::down, 60, true, 1);
    if (!check(rig.window(), "lobby: the window again")) return;
    rig.press(b::b, 90, false, 1);
    rig.settle(600);
    travel::leave(engine, 1, travel::kFirstPoint + 40);
    rig.step();
    check(told(rig, 1) && !engine.demo().running() && !engine.pending_stage(), "lobby: no trip into another part while they are apart");
    put(rig, 0, {bank->spots[0].position.x, bank->spots[0].position.y, bank->spots[0].position.z + 20});
    rig.settle(600);
    travel::leave(engine, 1, travel::kFirstPoint + 40);
    rig.step();
    check(engine.demo().running() != 0, "lobby: together they leave");
    check(rig.settle() && lower(engine.stage_name()) == "stagml13", "lobby: both arrive in the Shop Area");
    check(engine.player_cameras() == 3 && engine.party_together(0), "lobby: side by side, each with a camera");
}

// A keeper whose service is another stage does not take a far player along.
void keeper(const std::filesystem::path& data) {
    Rig rig(data, "lan_cameras_keeper", 2);
    rig.engine->set_lan_session(true);
    open_story(rig);
    if (!check(rig.enter("stagml12", travel::kFirstPoint + 20), "keeper: at the Save Keeper")) return;
    put(rig, 1, travel::place_of(travel::kFirstPoint + 21)->spots[0].position);
    rig.idle(30);
    if (!check(!rig.engine->party_together(0), "keeper: apart")) return;
    bool notice = false, left = false;
    for (int i = 0; i < 1500 && !notice; ++i) {
        rig.step(i % 40 < 3 ? b::a : 0u);
        notice = told(rig, 0);
        left = left || rig.engine->pending_stage().has_value();
    }
    check(notice && !left, "keeper: he asks for everybody");
    for (int i = 0; i < 600 && rig.engine->demo().running(); ++i) {
        rig.step(i % 40 < 3 ? b::a : 0u);
        left = left || rig.engine->pending_stage().has_value();
    }
    check(!left && lower(rig.engine->stage_name()) == "stagml12" && rig.settle(1200), "keeper: the talk ends, everybody stays with control");
}

void offline(const std::filesystem::path& data) {
    Rig rig(data, "lan_cameras_offline", 2);
    if (!check(rig.enter("dng102b1", 0), "offline: starts")) return;
    check(rig.engine->player_cameras() == 0 && !rig.engine->online().leash_off && rig.engine->party_together(0), "offline: one camera for both, as ever");
}

} // namespace

int main(int argc, char** argv) {
    const auto data = test_data(argc, argv);
    if (data.empty()) {
        std::cout << "lan_cameras: skipped, no game data\n";
        return finish("lan_cameras");
    }
    try {
        field(data);
        left_behind(data);
        lobby(data);
        keeper(data);
        offline(data);
    } catch (const std::exception& e) {
        check(false, std::string("stopped: ") + e.what());
    }
    return finish("lan_cameras");
}
