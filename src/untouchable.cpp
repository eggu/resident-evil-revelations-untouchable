// RERev Untouchable: auto dodge, auto tech (melee) and a run speed boost for Resident Evil Revelations Steam 13298487.
// Each feature runs inside the game's own code path for the local player (+0xe30 == 1), so the game still decides
// what is possible; settings come from RERev.Untouchable.ini next to the ASI, reread when the file changes.
#include <windows.h>
#include <xinput.h>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "MinHook.h"

namespace {
#define THISCALL __attribute__((thiscall))
template <class T> T &field(const void *object, unsigned offset) { return *(T *)((const BYTE *)object + offset); }

// ---- Settings ----
enum AutoDodge { DodgeOff, DodgeAlways, DodgeWhileHeld, DodgeWhileMoving };
enum AutoTech { TechOff, TechNormal, TechStrong };
constexpr int kPadButton = 0x10000, kPadTrigger = 0x20000; // above virtual keys: XINPUT_GAMEPAD_* mask, trigger 0/1
struct Settings {
    int autoDodge = DodgeWhileMoving, dodgeKey = VK_CAPITAL, autoTech = TechNormal;
    float runSpeed = 1.3f, strafeSpeed = 1.3f, turnSpeed = 1.3f;
};
// Read by the game thread only; replaced whole when the INI changes.
Settings settings;
char iniPath[MAX_PATH], logPath[MAX_PATH];

void log_line(const char *line) {
    if (FILE *f = fopen(logPath, "ab")) {
        fprintf(f, "[%lu] %s\r\n", GetTickCount(), line);
        fclose(f);
    }
}

const struct { const char *name; int key; } kHoldKeys[] = {
    {"CapsLock", VK_CAPITAL}, {"Mouse4", VK_XBUTTON1}, {"Mouse5", VK_XBUTTON2}, {"Mouse3", VK_MBUTTON}, {"LAlt", VK_LMENU},
    {"Z", 'Z'}, {"X", 'X'}, {"C", 'C'}, {"V", 'V'}, {"B", 'B'},
    {"PadLB", kPadButton | XINPUT_GAMEPAD_LEFT_SHOULDER}, {"PadRB", kPadButton | XINPUT_GAMEPAD_RIGHT_SHOULDER},
    {"PadLT", kPadTrigger | 0}, {"PadRT", kPadTrigger | 1}, {"PadL3", kPadButton | XINPUT_GAMEPAD_LEFT_THUMB},
    {"PadR3", kPadButton | XINPUT_GAMEPAD_RIGHT_THUMB}, {"PadA", kPadButton | XINPUT_GAMEPAD_A}, {"PadB", kPadButton | XINPUT_GAMEPAD_B},
    {"PadX", kPadButton | XINPUT_GAMEPAD_X}, {"PadY", kPadButton | XINPUT_GAMEPAD_Y}, {"PadBack", kPadButton | XINPUT_GAMEPAD_BACK},
    {"PadUp", kPadButton | XINPUT_GAMEPAD_DPAD_UP}, {"PadDown", kPadButton | XINPUT_GAMEPAD_DPAD_DOWN},
    {"PadLeft", kPadButton | XINPUT_GAMEPAD_DPAD_LEFT}, {"PadRight", kPadButton | XINPUT_GAMEPAD_DPAD_RIGHT}};

int ini_int(const char *key, int fallback, int low, int high) {
    int v = (int)GetPrivateProfileIntA("Untouchable", key, fallback, iniPath);
    return v >= low && v <= high ? v : fallback;
}
float ini_speed(const char *key, float fallback) {
    char value[32], *end;
    GetPrivateProfileStringA("Untouchable", key, "", value, sizeof value, iniPath);
    float speed = strtof(value, &end);
    if (end != value && speed >= 0.5f && speed <= 3)
        return speed;
    if (!*value) // not in an older INI
        return fallback;
    char line[64];
    snprintf(line, sizeof line, "Invalid %s (0.5-3); %.2f used", key, fallback);
    log_line(line);
    return fallback;
}
void load_settings() {
    Settings s;
    s.autoDodge = ini_int("AutoDodge", s.autoDodge, DodgeOff, DodgeWhileMoving);
    s.autoTech = ini_int("AutoTech", s.autoTech, TechOff, TechStrong);
    char value[32];
    GetPrivateProfileStringA("Untouchable", "DodgeKey", "CapsLock", value, sizeof value, iniPath);
    bool known = false;
    for (const auto &k : kHoldKeys)
        if (!_stricmp(value, k.name))
            s.dodgeKey = k.key, known = true;
    if (!known)
        log_line("Invalid DodgeKey; CapsLock used");
    s.runSpeed = ini_speed("RunSpeed", s.runSpeed);
    s.strafeSpeed = ini_speed("StrafeSpeed", s.strafeSpeed);
    s.turnSpeed = ini_speed("TurnSpeed", s.turnSpeed);
    settings = s;
    char line[128];
    snprintf(line, sizeof line, "Settings: AutoDodge=%d AutoTech=%d RunSpeed=%.2f StrafeSpeed=%.2f TurnSpeed=%.2f", s.autoDodge,
             s.autoTech, s.runSpeed, s.strafeSpeed, s.turnSpeed);
    log_line(line);
}
// Game thread, about once a second: reload when the INI's write time changes.
void reload_if_changed() {
    static DWORD lastCheck;
    static FILETIME lastWrite;
    DWORD now = GetTickCount();
    if (now - lastCheck < 1000)
        return;
    lastCheck = now;
    WIN32_FILE_ATTRIBUTE_DATA data;
    if (GetFileAttributesExA(iniPath, GetFileExInfoStandard, &data) && CompareFileTime(&data.ftLastWriteTime, &lastWrite)) {
        lastWrite = data.ftLastWriteTime;
        load_settings();
    }
}

// ---- Input ----
bool game_in_front() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}
// Gamepad: what the game itself reads through XINPUT1_3 XInputGetState, any slot.
typedef DWORD(WINAPI *GetState)(DWORD, XINPUT_STATE *);
GetState originalGetState;
volatile WORD padButtons[XUSER_MAX_COUNT];
volatile BYTE padTriggers[XUSER_MAX_COUNT][2];
volatile SHORT padStick[XUSER_MAX_COUNT][2]; // left stick X, Y
DWORD WINAPI get_state(DWORD slot, XINPUT_STATE *state) {
    DWORD result = originalGetState(slot, state);
    if (slot < XUSER_MAX_COUNT) {
        bool ok = result == ERROR_SUCCESS && state;
        padButtons[slot] = ok ? state->Gamepad.wButtons : 0;
        padTriggers[slot][0] = ok ? state->Gamepad.bLeftTrigger : 0;
        padTriggers[slot][1] = ok ? state->Gamepad.bRightTrigger : 0;
        padStick[slot][0] = ok ? state->Gamepad.sThumbLX : 0;
        padStick[slot][1] = ok ? state->Gamepad.sThumbLY : 0;
    }
    return result;
}
// ponytail: mouse buttons through GetAsyncKeyState only; if the game holds the mouse exclusively, read DirectInput.
bool held(int key) {
    for (DWORD slot = 0; slot < XUSER_MAX_COUNT && key & (kPadButton | kPadTrigger); ++slot)
        if (key & kPadTrigger ? padTriggers[slot][key & 1] > XINPUT_GAMEPAD_TRIGGER_THRESHOLD : padButtons[slot] & (key & 0xffff))
            return true;
    return !(key & (kPadButton | kPadTrigger)) && (GetAsyncKeyState(key) & 0x8000) && game_in_front();
}
// ponytail: WASD and the arrow keys are the default bindings; rebound movement keys need the game's key config read.
bool moving() {
    for (DWORD slot = 0; slot < XUSER_MAX_COUNT; ++slot) {
        int x = padStick[slot][0], y = padStick[slot][1], dead = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
        if (x * x + y * y > dead * dead)
            return true;
    }
    for (int vk : {(int)'W', (int)'A', (int)'S', (int)'D', VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT})
        if (GetAsyncKeyState(vk) & 0x8000)
            return game_in_front();
    return false;
}

// ---- Auto dodge ----
// The elude check (0x6c5930) calls 0x6ad2b0(1), "may elude and the dodge input is buffered" ([+0xf3c] bit 5 and the
// +0x15a0 timer, set by 0x6b33a0). Answering with 0x6ad2b0(0), the same test without the input, runs the game's own
// elude path (dodge window, reach, line of sight, grabs, side, rank count) as if the dodge were pressed.
typedef BYTE(THISCALL *CanElude)(BYTE *, int);
CanElude originalCanElude;
constexpr uintptr_t kCanElude = 0x6ad2b0, kFromEludeCheck = 0x6c5945;
bool dodge_wanted() {
    switch (settings.autoDodge) {
    case DodgeAlways: return true;
    case DodgeWhileHeld: return held(settings.dodgeKey);
    case DodgeWhileMoving: return moving();
    default: return false;
    }
}
BYTE THISCALL can_elude(BYTE *player, int input) {
    if (input && (uintptr_t)__builtin_return_address(0) == kFromEludeCheck && field<int>(player, 0xe30) == 1) {
        reload_if_changed();
        if (dodge_wanted())
            input = 0;
    }
    return originalCanElude(player, input);
}

// ---- Auto tech ----
// The player's tech handler [p+0x134c] (0x681040) shows its prompt (flags +0xc bit 0) when 0x6a7230 finds a staggered
// enemy in reach, and requests the tech (0x6a8060: target unit id [unit+0xe2c] at [p+0x1340], flags bit 1) once its
// action command [+0x10] reports a press at +0x78. ChargeActionTechState (0x14/0x15, update 0x689780) then winds up
// (step [[state+4]+0x14] 0) and charges (step 1, countdown at state+0x28: +0x8 left, +0x10 bit 1 done). It ends when the
// handler flags get bit 3 (0x680fe0) or bit 2 (0x680f80), the callbacks the action command fires on the real button:
// 0x6847f0 sees them and 0x684830 strikes (state 0x16, bit 2 passed as the charged flag). Writing +0x78 back to 0 is no
// release, so the mod calls those callbacks itself. States are the FSM array [fsm+0x30] (count +0x34), as 0x49bee0.
// Tech targets are the list at [0x1169394]+0x58..+0x5c (node next +0x8, entry [node+0x10], unit entry+0x18).
typedef void(THISCALL *TechInput)(BYTE *);
TechInput originalTech;
typedef void(THISCALL *TechEnd)(BYTE *, int);
constexpr uintptr_t kTechInput = 0x681040, kPlayerManager = 0x1169394, kEndNormal = 0x680fe0, kEndCharged = 0x680f80;
// Still a tech target: the enemy has not recovered from the stagger yet.
bool tech_target_open(int id) {
    const BYTE *manager = *(BYTE **)kPlayerManager;
    if (!manager || id == -1)
        return false;
    const BYTE *node = field<BYTE *>(manager, 0x58), *end = field<BYTE *>(manager, 0x5c);
    for (int guard = 0; node && node != end && guard < 256; node = field<BYTE *>(node, 8), ++guard) {
        const BYTE *entry = field<BYTE *>(node, 0x10), *unit = entry ? field<BYTE *>(entry, 0x18) : nullptr;
        if (unit && field<int>(unit, 0xe2c) == id)
            return true;
    }
    return false;
}
// Strong tech: keep charging until it is full, the target recovers, or 3 s pass. Returns the release reason, or null.
const char *charge_done(const BYTE *techState, int target, DWORD start, bool &full) {
    const BYTE *step = techState ? field<BYTE *>(techState, 4) : nullptr;
    int phase = step ? field<int>(step, 0x14) : 2;
    full = phase > 1 || (phase == 1 && ((field<unsigned>(techState, 0x38) & 2) || field<float>(techState, 0x30) <= 0));
    return full                             ? "full"
           : !tech_target_open(target)      ? "target recovered"
           : GetTickCount() - start >= 3000 ? "time cap"
                                            : nullptr;
}
void log_moves(const BYTE *player, unsigned state); // diagnostic, below
void THISCALL tech_input(BYTE *handler) {
    BYTE *player = field<BYTE *>(handler, 4), *command = field<BYTE *>(handler, 0x10);
    const BYTE *fsm = player ? field<BYTE *>(player, 0xe80) : nullptr;
    bool local = fsm && field<int>(player, 0xe30) == 1;
    static int target = -1;
    static bool released, pressed;
    static DWORD chargeStart;
    if (local)
        log_moves(player, field<unsigned>(fsm, 0x3c));
    if (local && settings.autoTech != TechOff && command) {
        unsigned state = field<unsigned>(fsm, 0x3c);
        bool teching = state == 0x14 || state == 0x15;
        if (!teching) {
            released = false, chargeStart = 0;
            // Press to start the tech; release once afterwards so a real press still works. Not during the strike
            // (0x16): the prompt is back up there, and a new request cuts the strike off into another charge.
            bool press = (field<unsigned>(handler, 0xc) & 3) == 1 && state != 0x16;
            if (press)
                field<float>(command, 0x78) = 1; // positive as both the float (0x681150) and int (0x681d7a) tests read it
            else if (pressed)
                field<float>(command, 0x78) = 0;
            pressed = press;
        } else if (released) {
            return; // until the strike state: the handler would show the prompt again, clearing the release bits
        } else {
            if (pressed)
                field<float>(command, 0x78) = 0, pressed = false;
            bool full = false;
            const char *why = "normal";
            if (settings.autoTech == TechStrong && state < field<unsigned>(fsm, 0x34)) {
                // A new press of the action button (the command's press, or pad A) lets go early.
                static bool buttonWas;
                bool button = field<float>(command, 0x78) > 0 || held(kPadButton | XINPUT_GAMEPAD_A);
                bool buttonPressed = chargeStart && button && !buttonWas;
                buttonWas = button;
                if (!chargeStart)
                    chargeStart = GetTickCount();
                why = charge_done(field<BYTE **>(fsm, 0x30)[state], target, chargeStart, full);
                if (!why && buttonPressed)
                    why = "button";
            }
            if (why) {
                ((TechEnd)(full ? kEndCharged : kEndNormal))(handler, 0);
                released = true;
                char line[64];
                snprintf(line, sizeof line, "Tech released: %s", why);
                log_line(line);
                return;
            }
        }
    }
    originalTech(handler);
    if (local && field<int>(player, 0x1344) == 1)
        target = field<int>(player, 0x1340);
}

// ---- Movement diagnostic ----
// ponytail: temporary, to find which state and motion strafing uses; remove once StrafeSpeed is wired.
void log_moves(const BYTE *player, unsigned state) {
    static unsigned last[5];
    unsigned now[5] = {state, field<WORD>(player, 0x2d4), field<unsigned>(player, 0xf08), field<unsigned>(player, 0xf10),
                       field<unsigned>(player, 0xf14)};
    if (!memcmp(now, last, sizeof now))
        return;
    memcpy(last, now, sizeof now);
    char line[96];
    snprintf(line, sizeof line, "Move: state=%#x motion=%#x f08=%u f10=%u f14=%u speed=%.2f", now[0], now[1], now[2], now[3],
             now[4], field<float>(player, 0x32c));
    log_line(line);
}

// ---- Run speed ----
// 0x6b3e40 returns the run motion speed (custom +0xf54 when +0xf50 == 1, else the speed type table); the run states
// multiply their motion playback by it (0x692410, 0x692b00, 0x692b52), and the player moves by root motion.
typedef float(THISCALL *RunSpeed)(BYTE *);
RunSpeed originalRunSpeed;
constexpr uintptr_t kRunSpeed = 0x6b3e40;
float THISCALL run_speed(BYTE *player) {
    float speed = originalRunSpeed(player);
    return field<int>(player, 0xe30) == 1 ? speed * settings.runSpeed : speed;
}

// ---- Strafe and turn speed ----
// With sideways input (strafe, f10 == 4 in the log) the locomotion update (0x691xxx) turns the body toward the camera
// yaw [p+0xf4c] through 0x6adac0(delta, out) (from 0x691634; it clamps the step to the angle left and writes *out, added
// to the yaw by 0x9ced50), and plays the side motion (0x43d/0x43e, 0x447/0x448; move type 4) at 0x6a9190() (from
// 0x69201a) times the table speed.
typedef BYTE(THISCALL *TurnStep)(BYTE *, float, float *);
TurnStep originalTurnStep;
typedef float(THISCALL *MoveSpeed)(BYTE *);
MoveSpeed originalMoveSpeed;
constexpr uintptr_t kTurnStep = 0x6adac0, kFromTurn = 0x691639, kMoveSpeed = 0x6a9190, kFromStrafeMotion = 0x69201f;
BYTE THISCALL turn_step(BYTE *player, float delta, float *out) {
    if ((uintptr_t)__builtin_return_address(0) != kFromTurn || field<int>(player, 0xe30) != 1)
        return originalTurnStep(player, delta, out);
    BYTE result = originalTurnStep(player, delta * settings.turnSpeed, out);
    static DWORD lastLog;
    if (GetTickCount() - lastLog > 1000) { // ponytail: temporary diagnostic, with the Move lines
        lastLog = GetTickCount();
        char line[80];
        snprintf(line, sizeof line, "Turn step: %.4f x %.2f -> %.4f", delta, settings.turnSpeed, out ? *out : 0.f);
        log_line(line);
    }
    return result;
}
float THISCALL move_speed(BYTE *player) {
    float speed = originalMoveSpeed(player);
    if ((uintptr_t)__builtin_return_address(0) != kFromStrafeMotion || field<int>(player, 0xe30) != 1)
        return speed;
    static DWORD lastLog;
    if (GetTickCount() - lastLog > 1000) { // ponytail: temporary diagnostic, with the Move lines
        lastLog = GetTickCount();
        char line[80];
        snprintf(line, sizeof line, "Strafe motion: base %.2f x %.2f", speed, settings.strafeSpeed);
        log_line(line);
    }
    return speed * settings.strafeSpeed;
}

bool hook(uintptr_t target, const char *prologue, unsigned size, void *detour, void **original, const char *name) {
    bool okay = !memcmp((void *)target, prologue, size) && MH_CreateHook((void *)target, detour, original) == MH_OK &&
                MH_EnableHook((void *)target) == MH_OK;
    char line[96];
    snprintf(line, sizeof line, okay ? "%s hook ready" : "%s hook failed; unavailable", name);
    log_line(line);
    return okay;
}
} // namespace

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;
    DisableThreadLibraryCalls(instance);
    DWORD len = GetModuleFileNameA(instance, iniPath, MAX_PATH);
    char *slash = strrchr(iniPath, '\\');
    if (!len || len >= MAX_PATH || !slash || slash - iniPath + 28 >= MAX_PATH)
        return TRUE;
    strcpy(slash + 1, "RERev.Untouchable.log");
    strcpy(logPath, iniPath);
    strcpy(slash + 1, "RERev.Untouchable.ini");
    DeleteFileA(logPath);
    log_line("RERev Untouchable 0.1.6");
    const BYTE *base = (const BYTE *)GetModuleHandle(nullptr);
    const IMAGE_NT_HEADERS32 *pe = (const IMAGE_NT_HEADERS32 *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    if (base != (const BYTE *)0x400000 || pe->FileHeader.TimeDateStamp != 0x65a78e7e || pe->OptionalHeader.SizeOfImage != 0xe1a000)
        return log_line("Unsupported game build; disabled"), TRUE;
    load_settings();
    MH_STATUS init = MH_Initialize();
    if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED)
        return log_line("MinHook unavailable; disabled"), TRUE;
    hook(kCanElude, "\x83\xec\x0c\x53\x56\x8b\xf1", 7, (void *)can_elude, (void **)&originalCanElude, "Auto dodge");
    hook(kTechInput, "\x55\x8b\xec\x83\xe4\xf0\x83\xec\x18", 9, (void *)tech_input, (void **)&originalTech, "Auto tech");
    hook(kRunSpeed, "\x57\x8b\xf9\x83\xbf\x50\x0f\x00\x00\x01", 10, (void *)run_speed, (void **)&originalRunSpeed, "Run speed");
    hook(kTurnStep, "\x55\x8b\xec\x83\xe4\xf0\x83\xec\x34", 9, (void *)turn_step, (void **)&originalTurnStep, "Turn step");
    hook(kMoveSpeed, "\x51\xf3\x0f\x10\x05\xd0\xb1\xfe\x00", 9, (void *)move_speed, (void **)&originalMoveSpeed, "Strafe motion");
    HMODULE xinput = GetModuleHandleA("XINPUT1_3.dll"); // imported by rerev.exe, so loaded before this ASI
    void *getState = xinput ? (void *)GetProcAddress(xinput, "XInputGetState") : nullptr;
    if (!getState || MH_CreateHook(getState, (void *)get_state, (void **)&originalGetState) != MH_OK || MH_EnableHook(getState) != MH_OK)
        log_line("XInput hook failed; gamepad keys and stick unavailable");
    return TRUE;
}
