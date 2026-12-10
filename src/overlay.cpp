// Settings panel drawn with Dear ImGui at the game's own Present call, as RERev Intel Map does (its main.cpp). The two
// mods share the Present call site by chaining, and each keeps its own ImGui context, window procedure and input capture.
#include "untouchable.h"
#include <d3d9.h>
#include <dinput.h>
#include <cstdio>
#include <cstring>
#include "MinHook.h"
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

// ---- Panel input ----
static volatile LONG panel = 0, mouseOnPanel = 1;
static HWND gameWindow;
static WNDPROC oldWndProc;
static CRITICAL_SECTION guiLock;
static bool guiReady, guiAttempted;
static bool capturing() { return panel && gameWindow && game_in_front(); }

// The game reads keyboard and mouse through DirectInput 8; while the cursor is on the panel the game gets nothing.
typedef HRESULT(WINAPI *StateFn)(IDirectInputDevice8A *, DWORD, LPVOID);
typedef HRESULT(WINAPI *DataFn)(IDirectInputDevice8A *, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
static StateFn originalState[2];
static DataFn originalData[2];
static bool held_back() { return capturing() && mouseOnPanel; }
template <int I> static HRESULT WINAPI input_state(IDirectInputDevice8A *d, DWORD size, LPVOID data) {
    HRESULT hr = originalState[I](d, size, data);
    if (SUCCEEDED(hr) && data && held_back())
        memset(data, 0, size);
    return hr;
}
template <int I>
static HRESULT WINAPI input_data(IDirectInputDevice8A *d, DWORD size, LPDIDEVICEOBJECTDATA data, LPDWORD count, DWORD flags) {
    HRESULT hr = originalData[I](d, size, data, count, flags);
    if (SUCCEEDED(hr) && count && held_back())
        *count = 0;
    return hr;
}
static bool install_input() {
    IDirectInput8A *di = nullptr;
    if (FAILED(DirectInput8Create(GetModuleHandle(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8A, (void **)&di, nullptr)))
        return false;
    void *seenState = nullptr, *seenData = nullptr;
    bool okay = true;
    for (int i = 0; i < 2 && okay; i++) {
        IDirectInputDevice8A *device = nullptr;
        if (FAILED(di->CreateDevice(i ? GUID_SysMouse : GUID_SysKeyboard, &device, nullptr)))
            okay = false;
        else {
            void **v = *(void ***)device;
            if (v[9] != seenState && (okay = MH_CreateHook(v[9], i ? (void *)input_state<1> : (void *)input_state<0>,
                                                          (void **)&originalState[i]) == MH_OK))
                MH_QueueEnableHook(seenState = v[9]);
            if (okay && v[10] != seenData && (okay = MH_CreateHook(v[10], i ? (void *)input_data<1> : (void *)input_data<0>,
                                                                  (void **)&originalData[i]) == MH_OK))
                MH_QueueEnableHook(seenData = v[10]);
            device->Release();
        }
    }
    di->Release();
    return okay && MH_ApplyQueued() == MH_OK;
}
static LRESULT CALLBACK window_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    if (capturing()) {
        EnterCriticalSection(&guiLock);
        ImGui_ImplWin32_WndProcHandler(window, msg, wp, lp);
        LeaveCriticalSection(&guiLock);
        bool mouse = msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST, keys = msg >= WM_KEYFIRST && msg <= WM_KEYLAST;
        if (mouseOnPanel && (mouse || keys || msg == WM_INPUT))
            return 0;
    }
    return CallWindowProc(oldWndProc, window, msg, wp, lp);
}
static void poll_panel_key() {
    static bool down;
    bool now = (GetAsyncKeyState(settings.panelKey) & 0x8000) != 0;
    if (now && !down && game_in_front())
        InterlockedExchange(&panel, !panel);
    down = now;
}

// ---- Overlay ----
// Under Wine the window can be larger than the back buffer; draw in back-buffer pixels so it is stretched like the game.
static void to_back_buffer(ImDrawData *data, float width, float height) {
    if (width <= 0 || height <= 0 || data->DisplaySize.x <= 0 || data->DisplaySize.y <= 0 ||
        (data->DisplaySize.x == width && data->DisplaySize.y == height))
        return;
    ImVec2 scale(width / data->DisplaySize.x, height / data->DisplaySize.y);
    for (ImDrawList *list : data->CmdLists)
        for (ImDrawVert &v : list->VtxBuffer)
            v.pos.x *= scale.x, v.pos.y *= scale.y;
    data->ScaleClipRects(scale);
    data->DisplaySize = ImVec2(width, height);
}
static void render(IDirect3DDevice9 *device) {
    IDirect3DSurface9 *back = nullptr, *target = nullptr, *depth = nullptr;
    if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)))
        return;
    D3DSURFACE_DESC desc;
    if (SUCCEEDED(back->GetDesc(&desc))) {
        to_back_buffer(ImGui::GetDrawData(), (float)desc.Width, (float)desc.Height);
        device->GetRenderTarget(0, &target);
        device->GetDepthStencilSurface(&depth);
        device->SetRenderTarget(0, back);
        device->SetDepthStencilSurface(nullptr);
        if (SUCCEEDED(device->BeginScene())) {
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData()); // saves and restores the device state itself
            device->EndScene();
        }
        device->SetRenderTarget(0, target);
        device->SetDepthStencilSurface(depth);
        if (target)
            target->Release();
        if (depth)
            depth->Release();
    }
    back->Release();
}
static void draw_frame(IDirect3DDevice9 *device) {
    if (!capturing())
        return;
    // ImGui runs on a clean FPU; the game's x87/SSE state is restored before returning.
    alignas(16) static unsigned char fpu[512];
    __asm__ volatile("fxsave %0\n\tfninit" : "=m"(fpu));
    ImGui::GetIO().MouseDrawCursor = true;
    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    if (!draw_panel())
        InterlockedExchange(&panel, 0);
    ImGui::Render();
    render(device);
    InterlockedExchange(&mouseOnPanel, ImGui::GetIO().WantCaptureMouse);
    __asm__ volatile("fxrstor %0" ::"m"(fpu));
}

// ---- Font ----
// One TTF for English and Korean, baked large with ASCII and the Hangul of this source (build/ko_glyphs.h).
#include "ko_glyphs.h"
static void load_font() {
    ImGuiIO &io = ImGui::GetIO();
    static const char *const fonts[] = {"malgun.ttf", "NanumGothic.ttf", "gulim.ttc", "unifont.ttf"};
    char folder[MAX_PATH], path[MAX_PATH + 32];
    UINT len = GetWindowsDirectoryA(folder, sizeof folder);
    for (const char *name : fonts) {
        snprintf(path, sizeof path, "%s\\Fonts\\%s", folder, name);
        if (!len || GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES)
            continue;
        ImFontConfig config;
        config.OversampleH = 1;
        if (io.Fonts->AddFontFromFileTTF(path, 32, &config, kKoGlyphs)) {
            io.FontGlobalScale = 0.5f; // panel text at 16 px
            return;
        }
    }
    io.Fonts->AddFontDefault();
    log_line("No TTF font in the Windows Fonts folder: default font, no Korean");
}

// ---- D3D9 ----
typedef HRESULT(WINAPI *ResetFn)(IDirect3DDevice9 *, D3DPRESENT_PARAMETERS *);
static ResetFn originalReset;
static HRESULT WINAPI reset(IDirect3DDevice9 *device, D3DPRESENT_PARAMETERS *p) {
    EnterCriticalSection(&guiLock);
    if (guiReady)
        ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = originalReset(device, p);
    if (guiReady && SUCCEEDED(hr))
        ImGui_ImplDX9_CreateDeviceObjects();
    LeaveCriticalSection(&guiLock);
    return hr;
}
static bool replace_slot(void **slot, void *expected, void *next) {
    DWORD old, ignored;
    if (!VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &old))
        return false;
    bool okay = InterlockedCompareExchangePointer(slot, next, expected) == expected;
    VirtualProtect(slot, sizeof(void *), old, &ignored);
    return okay;
}
static void init_gui(IDirect3DDevice9 *device) {
    guiAttempted = true;
    D3DDEVICE_CREATION_PARAMETERS p{};
    if (FAILED(device->GetCreationParameters(&p)) || !p.hFocusWindow)
        return log_line("No game window from the D3D9 device; panel disabled");
    // ImGui's device objects must be released around Reset, so Reset is chained before they exist.
    void **table = *(void ***)device;
    originalReset = (ResetFn)table[16];
    if (!replace_slot(&table[16], (void *)originalReset, (void *)reset))
        return log_line("D3D9 Reset chain failed; panel disabled");
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::StyleColorsDark();
    load_font();
    gameWindow = p.hFocusWindow;
    if (!ImGui_ImplWin32_Init(gameWindow) || !ImGui_ImplDX9_Init(device))
        return log_line("ImGui initialization failed; panel disabled");
    oldWndProc = (WNDPROC)SetWindowLongPtr(gameWindow, GWLP_WNDPROC, (LONG_PTR)window_proc);
    guiReady = oldWndProc != nullptr;
    log_line(guiReady ? "Settings panel ready" : "Window procedure hook failed; panel disabled");
    log_line(install_input() ? "DirectInput capture ready" : "DirectInput capture unavailable");
}
// Replaces `mov ecx,[eax]; mov edx,[ecx+0x44]` at sRender's Present call 0xb6c2ce with `mov edx, present`. Another
// RERev mod (Intel Map, Battle Buddy) may already hold the site with its own `mov edx, target`; that target is chained.
typedef HRESULT(WINAPI *PresentFn)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *);
static PresentFn nextPresent;
static HRESULT WINAPI present(IDirect3DDevice9 *device, const RECT *src, const RECT *dst, HWND window, const RGNDATA *dirty) {
    EnterCriticalSection(&guiLock);
    if (!guiAttempted)
        init_gui(device);
    if (guiReady) {
        poll_panel_key();
        draw_frame(device);
    }
    LeaveCriticalSection(&guiLock);
    return nextPresent ? nextPresent(device, src, dst, window, dirty) : device->Present(src, dst, window, dirty);
}
bool install_overlay() { // the game build is checked by the caller
    InitializeCriticalSection(&guiLock);
    BYTE *site = (BYTE *)0xb6c2ce;
    static const BYTE original[] = {0x8b, 0x08, 0x8b, 0x51, 0x44};
    if (site[0] == 0xba)
        memcpy(&nextPresent, site + 1, sizeof nextPresent);
    else if (memcmp(site, original, sizeof original))
        return false;
    BYTE patch[5] = {0xba};
    const uintptr_t target = (uintptr_t)present;
    memcpy(patch + 1, &target, sizeof target);
    DWORD old, ignored;
    if (!VirtualProtect(site, sizeof patch, PAGE_EXECUTE_READWRITE, &old))
        return false;
    memcpy(site, patch, sizeof patch);
    FlushInstructionCache(GetCurrentProcess(), site, sizeof patch);
    VirtualProtect(site, sizeof patch, old, &ignored);
    return true;
}
