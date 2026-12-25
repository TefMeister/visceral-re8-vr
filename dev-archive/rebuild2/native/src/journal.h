// journal.h -- rebuild 2 (2026-12-25, RE8-270): THE JOURNAL FROM THE LEFT BACK SPOT: the game's map / journal screen, opened on its Files page.
//
// The way in is the game's own scripted one, app.OpenSubMenuAction.update (0x141d18bc0) [inferred-static, the installed exe]:
//     GUIManager.createGUI(SubMenu, false) -> GlobalService.requestPause(InGamePartialNoMenu, true) -> handle.driver.order.show(false)
// The screen lets that pause go itself when it has gone (GUISubMenu.onFinishedHide), and shuts by its own Cancel or map button. It always
// starts on the map; the page is turned the way a click on its Files tab does it (GUISubMenu.onLateUpdate): the list's cursor and choice to
// 0, then scrollListSelectionChanged(). No map has to be owned.
//
// Before that, the game's own refusals are asked in the game's order (journalstep.h), the story's switch among them. Something cannot be
// asked, or "journal" stands in off.txt: the pad's map button is pressed instead (padpress.h), as before: the map page, the game decides.
// The making and the turning are requests of the gate (RULE 5). [compile-verified 2026-12-25; NOT run]
#pragma once
#include "base.h"

#include <string>

namespace vr8::journal {

void ask(const char* who);     // from backspots.cpp's frame step
void frame();                  // UpdateBehavior pre, with backspots::frame()
bool screen_up();              // ready.cpp: the map / journal shows. The game does not count it in exclusiveArrayLastIndex as it does the case or the pause menu
std::string state_json();      // ,"journal":{...}

} // namespace vr8::journal
