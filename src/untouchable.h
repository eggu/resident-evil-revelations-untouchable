#pragma once
#include <windows.h>

// ---- Settings (settings.cpp) ----
enum AutoDodge { DodgeOff, DodgeAlways, DodgeWhileHeld, DodgeWhileMoving };
enum AutoTech { TechOff, TechNormal, TechStrong };
enum Language { English, Korean };
constexpr int kPadButton = 0x10000, kPadTrigger = 0x20000; // above virtual keys: XINPUT_GAMEPAD_* mask, trigger 0/1
struct Settings {
    int autoDodge = DodgeWhileMoving, dodgeKey = VK_CAPITAL, autoTech = TechNormal;
    float runSpeed = 1.3f, walkSpeed = 1.3f, strafeSpeed = 1.3f, turnSpeed = 1.3f;
    int language = English, panelKey = VK_F8;
    bool partnerSpeed = true; // PartnerSpeed: the AI partner moves at the same speeds
    bool debugLog = false; // DebugLog: developer lines to RERev.Untouchable.debug.log
};
// Replaced whole: by the game thread when the INI changes, by the render thread from the panel.
extern Settings settings;
extern char iniPath[MAX_PATH], logPath[MAX_PATH], debugPath[MAX_PATH];
void log_line(const char *line);   // RERev.Untouchable.log: load, install and errors, for users
void debug_line(const char *line); // RERev.Untouchable.debug.log, only with DebugLog=1
void load_settings();
void reload_if_changed(); // game thread, checks about once a second
bool draw_panel();        // render thread, inside an ImGui frame; false when closed with its X

// ---- Input (untouchable.cpp) ----
bool game_in_front();

// ---- Overlay (overlay.cpp) ----
bool install_overlay(); // at load; the ImGui setup itself waits for the first Present
