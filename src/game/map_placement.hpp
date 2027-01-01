#pragma once

// Whether this picture has the minimap, and where it stands. Everything that
// hides or moves the map is decided here, so the tests can ask for it without
// a graphics context. GlobalMap::draw only draws what this returns.
#include "map_floor.hpp"
#include "map_markers.hpp"
#include "map_options.hpp"
#include "overhead_labels.hpp"

#include "dw4/engine/managers.hpp"

#include <optional>
#include <span>
#include <vector>

namespace dw4::game {

// A dungeon floor's map is found, not given: its recorder (n_recorderdng) puts
// the original's own map up, and the floor's start.lua again on every later
// visit. Until then this floor has no minimap either. A stage without a
// recorder (the lobby, the fields, the quest dungeons) has no map to find and
// always shows it.
inline bool map_found(const engine::Engine& engine) {
    const auto* models = engine.get<engine::ModelCtrlManager>();
    if (!models) return true;
    bool recorder = false;
    for (const auto& ram : models->rams()) {
        if (ram->info_name == "n_recorderdng") recorder = true;
        else if (ram->generated && ram->info_name.starts_with("j_map") && ram->info_name != "j_mapcur") return true;
    }
    return !recorder;
}

// The view in the game's drawable viewport of width x height, origin at its
// upper left. Nothing while a window or an input lock, a talk or a scene has
// the picture, or with nobody to follow. floor() returns the stage's floor,
// or null while there is none; it runs only for a picture that has a map.
// `results`: the panel after a boss while it is open; it stands where the
// boss's HP bar was, and the map makes room for either.
template <typename Floor>
std::optional<MapView> map_placement(engine::Engine& engine, int own_slot, std::span<const online::RemoteSample> remote,
                                     const MapOptions& options, float width, float height, MapMarkers& reader,
                                     std::vector<MapMarker>& markers, Floor&& floor, const std::optional<HudPart>& results = {}) {
    // A lift or door can have demo work while the player still controls
    // their character. Only hide for an actual input or window lock, and
    // while a talk or a scene has the picture.
    if (OverheadLabels::window_open(engine) || map_scene(engine) || !map_found(engine)) return {};
    const auto centre = reader.collect(engine, own_slot, remote, markers);
    if (!centre) return {};
    const MapFloor* ground = floor();
    if (!ground) return {};
    const auto bar = boss_bar(engine);
    return map_view(width, height, centre->x, centre->z, *ground, options.size, options.zoom, options.fit, bar ? bar : results);
}

} // namespace dw4::game
