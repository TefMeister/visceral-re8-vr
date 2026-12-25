// journalstep.h -- rebuild 2 (2026-12-25, RE8-270): the RULES of the journal at the left back spot, no game in here (tests/journaltest.cpp).
//
// may_open() is the game's own list of refusals for its map / journal button, in the game's order, read off app.GUISupport.update
// (0x142c5b3c0) [inferred-static]: no map has to be owned; what shuts the screen is a story switch (IsPermitSubMenu).
// Turn walks the open screen to its Files page: the game always starts it on the map (app.GUISubMenu.onShow sets page 1).
#pragma once

namespace vr8::journalstep {

// what was read of the game; -1 = could not be asked, 0 = no, 1 = yes
struct Asked {
    int up = -1;             // the map / journal is up already
    int looking_at_item = -1, at_a_gimmick = -1;   // a thing held up to look at; a hand on a lever or a door of the game's own
    int paused = -1;         // any of the game's pauses
    int permitted = -1;      // the story's switch IsPermitSubMenu
    int in_play = -1;        // in play and no event, fade or system screen has the picture
    int restrained = -1;     // the game itself holds this screen shut (a player state that forbids it)
};

enum class Answer { OPEN, UP_ALREADY, ITEM_VIEW, GIMMICK, PAUSED, SEALED, NOT_IN_PLAY, RESTRAINED, CANNOT_ASK };

inline Answer may_open(const Asked& a) {
    if (a.up < 0 || a.paused < 0 || a.permitted < 0 || a.in_play < 0 || a.restrained < 0 || a.looking_at_item < 0 || a.at_a_gimmick < 0) return Answer::CANNOT_ASK;
    if (a.up == 1) return Answer::UP_ALREADY;
    if (a.looking_at_item == 1) return Answer::ITEM_VIEW;
    if (a.at_a_gimmick == 1) return Answer::GIMMICK;
    if (a.paused == 1) return Answer::PAUSED;
    if (a.permitted == 0) return Answer::SEALED;
    if (a.in_play == 0) return Answer::NOT_IN_PLAY;
    if (a.restrained == 1) return Answer::RESTRAINED;
    return Answer::OPEN;
}

inline const char* words(Answer a) {
    switch (a) {
    case Answer::OPEN: return "open";
    case Answer::UP_ALREADY: return "it is up already";
    case Answer::ITEM_VIEW: return "a thing is being looked at";
    case Answer::GIMMICK: return "the hands are on something of the game's";
    case Answer::PAUSED: return "the game is paused";
    case Answer::SEALED: return "the story has the map and journal shut here (IsPermitSubMenu is off)";
    case Answer::NOT_IN_PLAY: return "an event, a fade or a system screen has the picture";
    case Answer::RESTRAINED: return "the game holds this screen shut now";
    case Answer::CANNOT_ASK: break;
    }
    return "could not be asked";
}

enum class Does {
    NOTHING,
    TURN,            // ask for the Files page, once
    ON_FILES,        // it is there: done
    CLOSED,          // the player shut the screen (or it never got to the Files page before that): done
    NEVER_CAME,      // asked for and not up in time: the pause must be let go
    WOULD_NOT_TURN,  // turned, and the page is still the map's: done, the map stays up
};

struct Turn {
    static constexpr float COME_S = 2.0f;     // the screen is up this soon after it was asked for, or it is not coming
    static constexpr float TURNED_S = 1.5f;   // the page has changed this soon after the turn
    bool running = false, seen = false, turned = false;
    float asked_at = 0.0f, up_at = 0.0f, turned_at = 0.0f;

    void start(float now) { *this = {}; running = true; asked_at = now; }
    // up: the screen shows. page: 0 = Files, 1 = the map. can_turn: the game's own canChange() (the page is up, none is changing, files are
    // owned). The first map ever has the game's own help over it: can_turn stays false until that is shut, so there is no limit on that wait.
    Does step(bool up, int page, bool can_turn, float now) {
        if (!running) return Does::NOTHING;
        if (!seen) {
            if (!up) return now - asked_at < COME_S ? Does::NOTHING : stop(Does::NEVER_CAME);
            seen = true;
            up_at = now;
        }
        if (!up) return stop(Does::CLOSED);
        if (page == 0) return stop(Does::ON_FILES);
        if (turned) return now - turned_at < TURNED_S ? Does::NOTHING : stop(Does::WOULD_NOT_TURN);
        if (!can_turn) return Does::NOTHING;
        turned = true;
        turned_at = now;
        return Does::TURN;
    }

private:
    Does stop(Does d) { running = false; return d; }
};

} // namespace vr8::journalstep
