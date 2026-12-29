// RERev.Untouchable.ini next to the ASI, and the settings panel (F8 by default).
#include "untouchable.h"
#include <xinput.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "imgui.h"

Settings settings;
char iniPath[MAX_PATH], logPath[MAX_PATH];

void log_line(const char *line) {
    if (FILE *f = fopen(logPath, "ab")) {
        fprintf(f, "[%lu] %s\r\n", GetTickCount(), line);
        fclose(f);
    }
}

static const struct { const char *name; int key; } kHoldKeys[] = {
    {"CapsLock", VK_CAPITAL}, {"Mouse4", VK_XBUTTON1}, {"Mouse5", VK_XBUTTON2}, {"Mouse3", VK_MBUTTON}, {"LAlt", VK_LMENU},
    {"Z", 'Z'}, {"X", 'X'}, {"C", 'C'}, {"V", 'V'}, {"B", 'B'},
    {"PadLB", kPadButton | XINPUT_GAMEPAD_LEFT_SHOULDER}, {"PadRB", kPadButton | XINPUT_GAMEPAD_RIGHT_SHOULDER},
    {"PadLT", kPadTrigger | 0}, {"PadRT", kPadTrigger | 1}, {"PadL3", kPadButton | XINPUT_GAMEPAD_LEFT_THUMB},
    {"PadR3", kPadButton | XINPUT_GAMEPAD_RIGHT_THUMB}, {"PadA", kPadButton | XINPUT_GAMEPAD_A}, {"PadB", kPadButton | XINPUT_GAMEPAD_B},
    {"PadX", kPadButton | XINPUT_GAMEPAD_X}, {"PadY", kPadButton | XINPUT_GAMEPAD_Y}, {"PadBack", kPadButton | XINPUT_GAMEPAD_BACK},
    {"PadUp", kPadButton | XINPUT_GAMEPAD_DPAD_UP}, {"PadDown", kPadButton | XINPUT_GAMEPAD_DPAD_DOWN},
    {"PadLeft", kPadButton | XINPUT_GAMEPAD_DPAD_LEFT}, {"PadRight", kPadButton | XINPUT_GAMEPAD_DPAD_RIGHT}};
constexpr int kHoldKeyCount = sizeof kHoldKeys / sizeof *kHoldKeys;
constexpr float kSpeedMin = 0.5f, kSpeedMax = 3;

static const char *hold_key_name(int key) {
    for (const auto &k : kHoldKeys)
        if (k.key == key)
            return k.name;
    return "CapsLock";
}
static int ini_int(const char *key, int fallback, int low, int high) {
    int v = (int)GetPrivateProfileIntA("Untouchable", key, fallback, iniPath);
    return v >= low && v <= high ? v : fallback;
}
static float ini_speed(const char *key, float fallback) {
    char value[32], *end;
    GetPrivateProfileStringA("Untouchable", key, "", value, sizeof value, iniPath);
    float speed = strtof(value, &end);
    if (end != value && speed >= kSpeedMin && speed <= kSpeedMax)
        return speed;
    if (*value) { // missing in an older INI: quietly the default
        char line[64];
        snprintf(line, sizeof line, "Invalid %s (0.5-3); %.2f used", key, fallback);
        log_line(line);
    }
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
    s.walkSpeed = ini_speed("WalkSpeed", s.walkSpeed);
    s.strafeSpeed = ini_speed("StrafeSpeed", s.strafeSpeed);
    s.turnSpeed = ini_speed("TurnSpeed", s.turnSpeed);
    s.swimSpeed = ini_speed("SwimSpeed", s.swimSpeed);
    GetPrivateProfileStringA("Untouchable", "Language", "en", value, sizeof value, iniPath);
    s.language = !_stricmp(value, "ko") ? Korean : English;
    GetPrivateProfileStringA("Untouchable", "PanelKey", "F8", value, sizeof value, iniPath);
    int n = (value[0] == 'F' || value[0] == 'f') ? atoi(value + 1) : 0; // F1-F12 only: other keys are the game's
    if (n >= 1 && n <= 12)
        s.panelKey = VK_F1 + n - 1;
    else
        log_line("Invalid PanelKey; F8 used");
    s.partnerSpeed = ini_int("PartnerSpeed", 1, 0, 1);
    s.autoMash = ini_int("AutoMash", 1, 0, 1);
    settings = s;
    apply_swim_speed();
    char line[200];
    snprintf(line, sizeof line,
             "Settings: AutoDodge=%d AutoTech=%d AutoMash=%d RunSpeed=%.2f WalkSpeed=%.2f StrafeSpeed=%.2f TurnSpeed=%.2f SwimSpeed=%.2f PartnerSpeed=%d",
             s.autoDodge, s.autoTech, s.autoMash, s.runSpeed, s.walkSpeed, s.strafeSpeed, s.turnSpeed, s.swimSpeed, s.partnerSpeed);
    log_line(line);
}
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

// Written to a temporary file and moved over the INI, so a failed write keeps the previous settings.
static void save_settings() {
    const Settings &s = settings;
    char temporary[MAX_PATH + 8];
    snprintf(temporary, sizeof temporary, "%s.tmp", iniPath);
    FILE *f = fopen(temporary, "wb");
    if (!f)
        return log_line("Could not save settings");
    fprintf(f, "[Untouchable]\r\n; auto dodge: 0 off, 1 always, 2 while DodgeKey is held, 3 while moving (left stick, WASD, arrow keys)\r\n"
               "AutoDodge=%d\r\n; ",
            s.autoDodge);
    for (const auto &k : kHoldKeys)
        fprintf(f, "%s ", k.name);
    fprintf(f, "\r\nDodgeKey=%s\r\n", hold_key_name(s.dodgeKey));
    fprintf(f, "; auto tech (melee): 0 off, 1 on, 2 on with the strong (charged) tech\r\nAutoTech=%d\r\n", s.autoTech);
    fprintf(f, "; press repeatedly for you when the game asks (getting up, breaking free): 0 off, 1 on\r\nAutoMash=%d\r\n", s.autoMash);
    fprintf(f, "; run speed multiplier, 0.5-3 (1 = normal)\r\nRunSpeed=%g\r\n", s.runSpeed);
    fprintf(f, "; walk (forward and backward) speed multiplier, 0.5-3 (1 = normal)\r\nWalkSpeed=%g\r\n", s.walkSpeed);
    fprintf(f, "; strafe (sideways walk) speed multiplier, 0.5-3 (1 = normal)\r\nStrafeSpeed=%g\r\n", s.strafeSpeed);
    fprintf(f, "; turn toward the camera while strafing, speed multiplier, 0.5-3 (1 = normal)\r\nTurnSpeed=%g\r\n", s.turnSpeed);
    fprintf(f, "; swim speed multiplier, 0.5-3 (1 = normal)\r\nSwimSpeed=%g\r\n", s.swimSpeed);
    fprintf(f, "; the AI partner moves at the same speeds: 0 off, 1 on\r\nPartnerSpeed=%d\r\n", s.partnerSpeed);
    fprintf(f, "; settings panel: en or ko, and its key F1-F12\r\nLanguage=%s\r\nPanelKey=F%d\r\n", s.language == Korean ? "ko" : "en",
            s.panelKey - VK_F1 + 1);
    bool okay = !ferror(f);
    if (fclose(f))
        okay = false;
    if (!okay || !MoveFileExA(temporary, iniPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        log_line("Settings save failed; previous INI kept");
}

// ---- Panel ----
static const char *tr(const char *en, const char *ko) { return settings.language == Korean ? ko : en; }
static bool combo(const char *label, int &value, const char *const *items, int count) {
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 12);
    return ImGui::Combo(label, &value, items, count);
}
static bool speed_slider(const char *label, float &value) {
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 12);
    return ImGui::SliderFloat(label, &value, kSpeedMin, kSpeedMax, "x%.2f");
}
bool draw_panel() {
    Settings s = settings;
    bool open = true, changed = false;
    ImGui::SetNextWindowPos(ImVec2(60, 60), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("RERev Untouchable", &open, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse)) {
        ImGui::SeparatorText(tr("Auto dodge", "자동 회피"));
        const char *dodges[] = {tr("Off", "끔"), tr("Always", "항상"), tr("While the key is held", "키를 누르는 동안"),
                                tr("While moving", "이동하는 동안")};
        changed |= combo(tr("Mode##dodge", "방식##dodge"), s.autoDodge, dodges, 4);
        ImGui::BeginDisabled(s.autoDodge != DodgeWhileHeld);
        int key = 0;
        while (key < kHoldKeyCount - 1 && kHoldKeys[key].key != s.dodgeKey)
            ++key;
        const char *keys[kHoldKeyCount];
        for (int i = 0; i < kHoldKeyCount; ++i)
            keys[i] = kHoldKeys[i].name;
        if (combo(tr("Key", "키"), key, keys, kHoldKeyCount))
            s.dodgeKey = kHoldKeys[key].key, changed = true;
        ImGui::EndDisabled();

        ImGui::SeparatorText(tr("Auto tech (melee)", "자동 체술"));
        const char *techs[] = {tr("Off", "끔"), tr("On", "켜기"), tr("On, strong (charged)", "켜기, 강한 체술(차지)")};
        changed |= combo(tr("Mode##tech", "방식##tech"), s.autoTech, techs, 3);
        if (s.autoTech == TechStrong)
            ImGui::TextDisabled("%s", tr("Press the action button while charging to strike at once.",
                                         "차지 중 액션 버튼을 누르면 바로 때립니다."));

        ImGui::SeparatorText(tr("Button mashing", "버튼 연타"));
        changed |= ImGui::Checkbox(tr("Auto mash (getting up, breaking free)", "자동 연타 (일어나기, 잡혔을 때 벗어나기)"), &s.autoMash);

        ImGui::SeparatorText(tr("Movement speed", "이동 속도"));
        changed |= speed_slider(tr("Run", "달리기"), s.runSpeed);
        changed |= speed_slider(tr("Walk (forward, backward)", "걷기 (앞, 뒤)"), s.walkSpeed);
        changed |= speed_slider(tr("Strafe (sideways walk)", "평행 이동 (옆으로 걷기)"), s.strafeSpeed);
        changed |= speed_slider(tr("Turn while strafing", "평행 이동 중 회전"), s.turnSpeed);
        changed |= speed_slider(tr("Swim", "수영"), s.swimSpeed);
        changed |= ImGui::Checkbox(tr("Partner too", "파트너에도 적용"), &s.partnerSpeed);
        if (ImGui::Button(tr("Reset speeds", "속도 초기화")))
            s.runSpeed = s.walkSpeed = s.strafeSpeed = s.turnSpeed = s.swimSpeed = Settings().runSpeed, changed = true;

        ImGui::SeparatorText(tr("Panel", "설정창"));
        const char *languages[] = {"English", "한국어"};
        changed |= combo(tr("Language", "언어"), s.language, languages, 2);
        int panel = s.panelKey - VK_F1;
        const char *fkeys[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
        if (combo(tr("Panel key", "설정창 키"), panel, fkeys, 12))
            s.panelKey = VK_F1 + panel, changed = true;
    }
    static bool unsaved;
    unsaved |= changed;
    if (changed)
        settings = s, apply_swim_speed();
    if (unsaved && !ImGui::IsAnyItemActive()) { // a slider saves once when released
        unsaved = false;
        save_settings();
    }
    ImGui::End();
    return open;
}
