#pragma once

// Private to this fork's two keepers of the Terminal Area (gate_keeper.cpp,
// shop_keeper.cpp): a keeper's talk as native demo records.
#include "dw4/engine/engine.hpp"
#include "dw4/engine/managers.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace dw4::engine::keeper {

inline bool living(const Engine& engine, std::string_view name, int index) {
    if (const auto* models = engine.get<ModelCtrlManager>())
        for (const auto& ram : models->rams())
            if (ram->index == index && ram->generated && ram->info_name == name) return true;
    return false;
}

// LAN: a keeper whose service leads into another stage, while somebody is far away.
inline constexpr const char* kApart = "Everybody has to come along.\nGet together here first.";

// The talk's records, in the order func.lua's helpers queue them.
struct Talk {
    std::string model;
    int npc;
    int player;
    std::string name{}; // over the window (empty: the stage's own "Digi-Elf")
    std::unique_ptr<DemoWork> work = std::make_unique<DemoWork>();

    DemoRecord& set(std::string category, std::optional<std::string> name, int index, std::string command,
                    std::optional<std::string> argument = std::nullopt, std::int64_t delay = 0) {
        DemoRecord record;
        record.category = std::move(category);
        record.name = std::move(name);
        record.index = index;
        record.command = std::move(command);
        record.argument = std::move(argument);
        record.delay_frames = delay;
        return work->records.emplace_back(std::move(record));
    }
    // DMchkSD "!=0" / "==0": goes on once the answer is no / yes.
    void while_true(std::string category, std::string name, int index, std::string command, std::optional<std::string> argument = std::nullopt) {
        set(std::move(category), std::move(name), index, std::move(command), std::move(argument)).type = 2;
    }
    void until_true(std::string category, std::string name, int index, std::string command, std::optional<std::string> argument = std::nullopt) {
        set(std::move(category), std::move(name), index, std::move(command), std::move(argument)).type = 1;
    }
    void text(const std::string& line, const std::string& words, std::int64_t delay = 0) {
        set("TEXTCTL", std::nullopt, -1, "TEXTSET", line + "/" + words);
        set("TEXTCTL", std::nullopt, -1, "SWITCH", line + "/SET", delay);
    }
    void clear(const std::string& line) { set("TEXTCTL", std::nullopt, -1, "SWITCH", line + "/CLR"); }

    void open(bool background) { // funcOpenMessage("talk", ...)
        if (background) set("MODELCTRL", "i_bgclear", 0, "SQ_OPEN");
        else set("MODELCTRL", "i_bgclear", 0, "GENERATE", "SQ_OPEN");
        set("MODELCTRL", "i_talkwn", 0, "GENERATE", "SQ_OPENL");
        set("MODELCTRL", model + "ic", 0, "GENERATE", "SQ_OPENL");
        set("TEXTCTL", std::nullopt, -1, "COLOR", "TALKFONT03/font00/V<0.9,0.9,0.47>");
        set("TEXTCTL", std::nullopt, -1, "TEXTSET", name.empty() ? std::string("TALKFONT03/font00/I<36>") : "TALKFONT03/font00/" + name); // (this stage's own "Digi-Elf")
        until_true("MODELCTRL", "i_talkwn", 0, "ISRUN");
        until_true("MODELCTRL", "i_talkwn", 0, "ISSEQNAME", "SQ_OPENL");
        while_true("MODELCTRL", "i_talkwn", 0, "ISSEQNAME", "SQ_OPENL");
        set("TEXTCTL", std::nullopt, -1, "SWITCH", "TALKFONT03/font00/SET");
    }
    void say(const std::string& words) { // funcOneMessage
        text("TALKFONT02/font00", words);
        set("SELECTCTRL", "i_talkky", player, "GENERATE");
        while_true("SELECTCTRL", "i_talkky", player, "ISEND");
        until_true("SELECTCTRL", "i_talkky", player, "ISEND");
        clear("TALKFONT02/font00");
    }
    void choose(const std::string& first, const std::string& second) { // funcChoiceMessage
        text("TALKFONT02/font01", first, 12);
        text("TALKFONT02/font02", second, 12);
        set("SELECTCTRL", "i_messcr", player, "GENERATE", "NOCANCEL/I<2>/V<80,-2,0>", 12);
        while_true("SELECTCTRL", "i_messcr", player, "ISEND");
        until_true("SELECTCTRL", "i_messcr", player, "ISEND");
        clear("TALKFONT02/font01");
        clear("TALKFONT02/font02");
        set("SELECTCTRL", "i_messcr", player, "GETSELECT").type = 3;
    }
    void when(int answer) {
        DemoRecord record;
        record.type = 4;
        record.case_value = answer;
        work->records.push_back(std::move(record));
    }
    void end_choice() {
        DemoRecord record;
        record.type = 5;
        work->records.push_back(std::move(record));
    }
    void put_away() { // the start of every *shop.lua
        set("MODELCTRL", "i_talkwn", 0, "SQ_CLOSEL");
        set("MODELCTRL", model + "ic", 0, "SQ_CLOSEL");
        clear("TALKFONT03/font00");
        while_true("MODELCTRL", "i_talkwn", 0, "ISRUN");
        set("MODELCTRL", model, npc, "SQ_WAIT");
    }
    // saveshop.lua, cardshop.lua: a menu stage, and the point to come back to.
    void to_stage(const std::string& stage, int point) {
        set("PLAYER", std::nullopt, -1, "OFCTRL");
        set("MODELCTRL", "i_fadewn01", 0, "GENERATE", "SQ_STCHANGE01");
        set("PLAYERPOINT", std::nullopt, -1, "SETGENERATEPOS", "I<" + std::to_string(point) + ">", 80);
        set("STAGECTL", std::nullopt, -1, "NEXTSTAGE", stage, 90);
    }
    void close() { // funcCloseMessage("talk", ...)
        set("MODELCTRL", "i_bgclear", 0, "SQ_ERAS", std::nullopt, 10);
        set("MODELCTRL", "i_talkwn", 0, "SQ_CLOSEL");
        set("MODELCTRL", model + "ic", 0, "SQ_CLOSEL");
        clear("TALKFONT03/font00");
        set("LAYERCTL", std::nullopt, -1, "SWITCH", "WN01/SET", 10);
        set("LAYERCTL", std::nullopt, -1, "SWITCH", "WN00/SET", 10);
        while_true("MODELCTRL", "i_talkwn", 0, "ISRUN");
        set("PLAYER", std::nullopt, -1, "ONCTRL");
        set("ENEMY", std::nullopt, -1, "ONCTRL");
        set("MODELCTRL", model, npc, "SQ_WAIT");
    }
};

} // namespace dw4::engine::keeper
