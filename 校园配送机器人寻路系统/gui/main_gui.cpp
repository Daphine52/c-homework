#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include "model.hpp"
#include "pathfinding.hpp"
#include "storage.hpp"

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr int ID_NEW = 1;
constexpr int ID_LOAD = 2;
constexpr int ID_SAVE = 3;
constexpr int ID_RUN = 4;
constexpr int ID_PLAY = 5;
constexpr int ID_STEP = 6;
constexpr int ID_RESET = 7;
constexpr int ID_ALGORITHM = 100;
constexpr int ID_TERRAIN = 101;
constexpr int ID_CANVAS = 200;
constexpr UINT_PTR TIMER_REPLAY = 1;

struct App {
    GridMap map;
    SearchResult result;
    ReplayController replay;
    bool playing = false;
    int brush = 0;
    Point hover{-1, -1};
    std::wstring status;
    HWND canvas = nullptr;
    HWND algorithmBox = nullptr;
    HWND terrainBox = nullptr;
    HWND playButton = nullptr;
};

const COLORREF COLORS[] = {
    RGB(235, 242, 248), RGB(45, 55, 65), RGB(146, 204, 116),
    RGB(244, 190, 75), RGB(158, 112, 77)
};

GridMap makeDefaultMap() {
    GridMap map = GridMap::createEmpty(16, 12, {0, 11}, {15, 0});
    const std::vector<Point> walls = {
        {3, 1}, {3, 2}, {3, 3}, {3, 4}, {3, 5}, {3, 6},
        {7, 5}, {8, 5}, {9, 5}, {7, 6}, {7, 7},
        {12, 8}, {12, 9}, {12, 10}, {13, 10}, {14, 10}
    };
    for (const Point& p : walls) map.cells[p.y][p.x] = 1;
    for (int x = 4; x <= 6; ++x) map.cells[8][x] = 2;
    for (int y = 8; y <= 10; ++y) map.cells[y][10] = 4;
    for (int x = 4; x <= 6; ++x) map.cells[2][x] = 3;
    return map;
}

std::wstring widen(const std::string& text) {
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, result.data(), size);
    result.pop_back();
    return result;
}

std::string narrow(const wchar_t* text) {
    if (!text || !*text) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
    result.pop_back();
    return result;
}

void createControl(HWND parent, const wchar_t* text, int id, int x, int y, int width,
                   DWORD extra = 0) {
    HWND control = CreateWindowExW(0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON | extra,
        x, y, width, 28, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        nullptr, nullptr);
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
}

HWND createCombo(HWND parent, int id, int x, int y, int width) {
    HWND combo = CreateWindowExW(0, WC_COMBOBOX, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        x, y, width, 160, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        nullptr, nullptr);
    SendMessageW(combo, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    return combo;
}

void updateButtons(App* app) {
    EnableWindow(app->playButton, app->replay.hasResult());
    const bool weighted = app->map.hasWeightedTerrain();
    EnableWindow(GetDlgItem(GetParent(app->canvas), ID_STEP), app->replay.hasResult());
    LRESULT selected = SendMessageW(app->algorithmBox, CB_GETCURSEL, 0, 0);
    if (weighted && selected == 2) {
        SendMessageW(app->algorithmBox, CB_SETCURSEL, 1, 0);
        app->status = L"加权地图不支持 BFS，已切换为 Dijkstra。";
    }
}

void invalidateCanvas(App* app) {
    if (app->canvas) InvalidateRect(app->canvas, nullptr, FALSE);
}

void clearSearch(App* app, const std::wstring& message) {
    KillTimer(app->canvas, TIMER_REPLAY);
    app->playing = false;
    app->result = SearchResult{};
    app->replay.load(app->result);
    SetWindowTextW(app->playButton, L"自动回放");
    app->status = message;
    updateButtons(app);
    invalidateCanvas(app);
}

bool chooseFile(HWND owner, std::wstring& path, bool save) {
    wchar_t buffer[32768] = {};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"校园地图文件 (*.txt)\0*.txt\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = buffer;
    ofn.nMaxFile = static_cast<DWORD>(std::size(buffer));
    ofn.lpstrDefExt = L"txt";
    ofn.lpstrTitle = save ? L"保存校园地图" : L"加载校园地图";
    ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
                (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    const BOOL ok = save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
    if (ok) path = buffer;
    return ok != FALSE;
}

void drawMap(App* app, HDC dc, const RECT& client) {
    const int left = 20;
    const int top = 12;
    const int availableWidth = client.right - client.left - left * 2;
    const int availableHeight = client.bottom - client.top - top - 38;
    if (availableWidth <= 0 || availableHeight <= 0) return;
    const int cell = (std::max)(3, (std::min)(64, (std::min)(
        availableWidth / app->map.width, availableHeight / app->map.height)));
    const int gridWidth = cell * app->map.width;
    const int gridHeight = cell * app->map.height;
    const int originX = left + (availableWidth - gridWidth) / 2;
    const int originY = top + (availableHeight - gridHeight) / 2;

    HBRUSH background = CreateSolidBrush(RGB(248, 250, 252));
    FillRect(dc, &client, background);
    DeleteObject(background);

    const SearchFrame* frame = app->replay.frame(app->result);
    std::vector<Point> path;
    if (app->result.found && (!frame || frame->goalReached)) path = app->result.path;

    for (int y = 0; y < app->map.height; ++y) {
        for (int x = 0; x < app->map.width; ++x) {
            const RECT rect{originX + x * cell, originY + y * cell,
                            originX + (x + 1) * cell, originY + (y + 1) * cell};
            HBRUSH brush = CreateSolidBrush(COLORS[app->map.cells[y][x]]);
            FillRect(dc, &rect, brush);
            DeleteObject(brush);
        }
    }

    auto pointRect = [&](const Point& p, int inset) -> RECT {
        return {originX + p.x * cell + inset, originY + p.y * cell + inset,
                originX + (p.x + 1) * cell - inset, originY + (p.y + 1) * cell - inset};
    };
    auto mark = [&](const Point& p, COLORREF color, int inset) {
        const RECT rect = pointRect(p, inset);
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    };

    if (frame) {
        const std::size_t explored = (std::min)(frame->exploredCount, app->result.visitedOrder.size());
        for (std::size_t i = 0; i < explored; ++i) {
            const Point& p = app->result.visitedOrder[i];
            if (app->map.cells[p.y][p.x] == 0) mark(p, RGB(177, 211, 235), (std::max)(2, cell / 5));
        }
        for (const Point& p : frame->frontier) mark(p, RGB(255, 218, 128), (std::max)(2, cell / 3));
        mark(frame->expanded, RGB(36, 116, 181), (std::max)(2, cell / 4));
    }
    for (const Point& p : path) mark(p, RGB(235, 68, 55), (std::max)(2, cell / 3));

    HPEN pen = CreatePen(PS_SOLID, 1, RGB(199, 208, 216));
    HPEN oldPen = static_cast<HPEN>(SelectObject(dc, pen));
    for (int x = 0; x <= app->map.width; ++x) {
        MoveToEx(dc, originX + x * cell, originY, nullptr);
        LineTo(dc, originX + x * cell, originY + gridHeight);
    }
    for (int y = 0; y <= app->map.height; ++y) {
        MoveToEx(dc, originX, originY + y * cell, nullptr);
        LineTo(dc, originX + gridWidth, originY + y * cell);
    }
    SelectObject(dc, oldPen);
    DeleteObject(pen);

    auto marker = [&](const Point& p, const wchar_t* text, COLORREF color) {
        const RECT rect = pointRect(p, 1);
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
        if (cell >= 14) {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(255, 255, 255));
            DrawTextW(dc, text, -1, const_cast<RECT*>(&rect),
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    };
    marker(app->map.start, L"S", RGB(25, 145, 80));
    marker(app->map.goal, L"G", RGB(206, 54, 54));

    if (app->hover.x >= 0 && app->map.inBounds(app->hover)) {
        const RECT rect = pointRect(app->hover, 1);
        HBRUSH brush = CreateSolidBrush(RGB(30, 90, 180));
        FrameRect(dc, &rect, brush);
        DeleteObject(brush);
    }

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(45, 55, 65));
    const int statusY = client.bottom - 29;
    std::wstring status = app->status;
    if (app->replay.hasResult()) {
        status = L"回放 " + std::to_wstring(app->replay.frameIndex() + 1) + L" / " +
                 std::to_wstring(app->replay.frameCount()) + L" 帧    " + app->status;
    }
    RECT statusRect{20, statusY, client.right - 20, client.bottom - 5};
    DrawTextW(dc, status.c_str(), -1, &statusRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (app->result.found) {
        std::wstring info = L"步数 " + std::to_wstring(app->result.pathSteps) + L"    代价 " +
            std::to_wstring(app->result.pathCost) + L"    扩展 " +
            std::to_wstring(app->result.expandedNodes) + L"    生成 " +
            std::to_wstring(app->result.generatedNodes);
        RECT infoRect{client.right - 390, statusY, client.right - 20, client.bottom - 5};
        DrawTextW(dc, info.c_str(), -1, &infoRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }
}

Point cellAt(App* app, int px, int py) {
    RECT client{};
    GetClientRect(app->canvas, &client);
    const int availableWidth = client.right - client.left - 40;
    const int availableHeight = client.bottom - client.top - 50;
    if (availableWidth <= 0 || availableHeight <= 0) return {-1, -1};
    const int cell = (std::max)(3, (std::min)(64, (std::min)(
        availableWidth / app->map.width, availableHeight / app->map.height)));
    const int originX = 20 + (availableWidth - cell * app->map.width) / 2;
    const int originY = 12 + (availableHeight - cell * app->map.height) / 2;
    const int x = (px - originX) / cell;
    const int y = (py - originY) / cell;
    if (!app->map.inBounds({x, y})) return {-1, -1};
    return {x, y};
}

void startSearch(App* app) {
    const int selected = static_cast<int>(SendMessageW(app->algorithmBox, CB_GETCURSEL, 0, 0));
    const Algorithm algorithm = selected == 1 ? Algorithm::Dijkstra :
                                selected == 2 ? Algorithm::BFS : Algorithm::AStar;
    app->result = findPath(app->map, algorithm, true);
    app->replay.load(app->result);
    app->playing = false;
    SetWindowTextW(app->playButton, L"自动回放");
    if (app->result.found) {
        app->status = widen(algorithmName(algorithm)) + L" 寻路成功；蓝色为已搜索，橙色为待扩展，红色为最终路径。";
    } else {
        app->status = widen(app->result.error.empty() ? "终点不可达。" : app->result.error);
    }
    updateButtons(app);
    invalidateCanvas(app);
}

LRESULT CALLBACK canvasProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    App* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    switch (message) {
        case WM_LBUTTONDOWN: {
            if (!app) return 0;
            const Point p = cellAt(app, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (!app->map.inBounds(p)) return 0;
            SetCapture(window);
            if (p != app->map.start && p != app->map.goal) app->map.cells[p.y][p.x] = app->brush;
            clearSearch(app, L"地图已编辑，请重新寻路。");
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (!app) return 0;
            const Point p = cellAt(app, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (p != app->hover) {
                app->hover = p;
                if ((wParam & MK_LBUTTON) && app->map.inBounds(p) &&
                    p != app->map.start && p != app->map.goal) {
                    app->map.cells[p.y][p.x] = app->brush;
                    clearSearch(app, L"地图已编辑，请重新寻路。");
                }
                invalidateCanvas(app);
            }
            return 0;
        }
        case WM_LBUTTONUP:
            ReleaseCapture();
            return 0;
        case WM_RBUTTONDOWN: {
            if (!app) return 0;
            const Point p = cellAt(app, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (!app->map.inBounds(p)) return 0;
            if ((GetKeyState(VK_SHIFT) & 0x8000) && p != app->map.start) {
                app->map.cells[p.y][p.x] = 0;
                app->map.goal = p;
                clearSearch(app, L"终点已更新（Shift + 右键）。");
            } else if (p != app->map.goal) {
                app->map.cells[p.y][p.x] = 0;
                app->map.start = p;
                clearSearch(app, L"起点已更新（右键）。");
            }
            return 0;
        }
        case WM_MOUSEWHEEL:
            if (app && app->replay.hasResult()) {
                const int direction = GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? -1 : 1;
                if (direction > 0) app->replay.stepForward();
                else app->replay.stepBack();
                invalidateCanvas(app);
            }
            return 0;
        case WM_TIMER:
            if (wParam == TIMER_REPLAY && app) {
                if (!app->replay.stepForward()) {
                    KillTimer(window, TIMER_REPLAY);
                    app->playing = false;
                    SetWindowTextW(app->playButton, L"重新回放");
                }
                invalidateCanvas(app);
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(window, &ps);
            if (app) {
                RECT client{};
                GetClientRect(window, &client);
                HDC memory = CreateCompatibleDC(dc);
                if (memory && client.right > 0 && client.bottom > 0) {
                    // 兼容 DC 默认没有绘图位图，必须先创建并选入，否则绘制结果不会显示。
                    HBITMAP bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
                    if (bitmap) {
                        HGDIOBJ oldBitmap = SelectObject(memory, bitmap);
                        HBRUSH brush = CreateSolidBrush(RGB(248, 250, 252));
                        HGDIOBJ oldBrush = SelectObject(memory, brush);
                        PatBlt(memory, 0, 0, client.right, client.bottom, PATCOPY);
                        SelectObject(memory, oldBrush);
                        DeleteObject(brush);
                        drawMap(app, memory, client);
                        BitBlt(dc, 0, 0, client.right, client.bottom, memory, 0, 0, SRCCOPY);
                        SelectObject(memory, oldBitmap);
                        DeleteObject(bitmap);
                    }
                }
                DeleteDC(memory);
            }
            EndPaint(window, &ps);
            return 0;
        }
        case WM_SIZE:
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        case WM_DESTROY:
            KillTimer(window, TIMER_REPLAY);
            return 0;
        default:
            return DefWindowProcW(window, message, wParam, lParam);
    }
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    App* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    switch (message) {
        case WM_CREATE: {
            app = new App{};
            app->map = makeDefaultMap();
            app->status = L"左键绘制地形，右键设起点，Shift + 右键设终点。";
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
            createControl(window, L"新建地图", ID_NEW, 12, 8, 88);
            createControl(window, L"加载地图", ID_LOAD, 108, 8, 88);
            createControl(window, L"保存地图", ID_SAVE, 204, 8, 88);
            createControl(window, L"开始寻路", ID_RUN, 300, 8, 96);
            createControl(window, L"算法：", 999, 414, 8, 54);
            app->algorithmBox = createCombo(window, ID_ALGORITHM, 470, 8, 150);
            SendMessageW(app->algorithmBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"A*（推荐）"));
            SendMessageW(app->algorithmBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Dijkstra"));
            SendMessageW(app->algorithmBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"BFS（等代价）"));
            SendMessageW(app->algorithmBox, CB_SETCURSEL, 0, 0);

            createControl(window, L"画笔地形：", 998, 12, 43, 76);
            app->terrainBox = createCombo(window, ID_TERRAIN, 90, 43, 132);
            const wchar_t* terrains[] = {L"道路（代价 1）", L"障碍物", L"草地（代价 2）",
                                         L"减速带（代价 3）", L"泥地（代价 5）"};
            for (const wchar_t* terrain : terrains) {
                SendMessageW(app->terrainBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(terrain));
            }
            SendMessageW(app->terrainBox, CB_SETCURSEL, 0, 0);
            app->playButton = CreateWindowExW(0, L"BUTTON", L"自动回放",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                238, 43, 96, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_PLAY)), nullptr, nullptr);
            SendMessageW(app->playButton, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
            createControl(window, L"上一帧", ID_RESET, 342, 43, 76);
            createControl(window, L"下一帧", ID_STEP, 426, 43, 76);
            createControl(window, L"回到首帧", 8, 510, 43, 88);
            createControl(window, L"编辑提示：左键绘制｜右键起点｜Shift+右键终点｜滚轮逐帧查看",
                          997, 12, 78, 780);
            app->canvas = CreateWindowExW(0, L"CampusCanvas", L"",
                WS_CHILD | WS_VISIBLE, 0, 110, 1200, 620, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_CANVAS)), nullptr, nullptr);
            SetWindowLongPtrW(app->canvas, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
            updateButtons(app);
            return 0;
        }
        case WM_COMMAND:
            if (!app) break;
            switch (LOWORD(wParam)) {
                case ID_NEW:
                    app->map = GridMap::createEmpty(16, 12, {0, 11}, {15, 0});
                    clearSearch(app, L"已创建空白地图。");
                    break;
                case ID_LOAD: {
                    std::wstring path;
                    if (chooseFile(window, path, false)) {
                        GridMap loaded;
                        std::string error;
                        if (loadMap(narrow(path.c_str()), loaded, error)) {
                            app->map = std::move(loaded);
                            clearSearch(app, L"地图加载成功。");
                        } else {
                            MessageBoxW(window, widen(error).c_str(), L"加载失败", MB_OK | MB_ICONERROR);
                        }
                    }
                    break;
                }
                case ID_SAVE: {
                    std::wstring path;
                    if (chooseFile(window, path, true)) {
                        std::string error;
                        if (!saveMap(narrow(path.c_str()), app->map, error)) {
                            MessageBoxW(window, widen(error).c_str(), L"保存失败", MB_OK | MB_ICONERROR);
                        } else {
                            app->status = L"地图已保存。";
                            invalidateCanvas(app);
                        }
                    }
                    break;
                }
                case ID_RUN:
                    startSearch(app);
                    break;
                case ID_PLAY:
                    if (app->replay.hasResult()) {
                        if (app->replay.atEnd()) app->replay.reset();
                        app->playing = !app->playing;
                        if (app->playing) SetTimer(app->canvas, TIMER_REPLAY, 180, nullptr);
                        else KillTimer(app->canvas, TIMER_REPLAY);
                        SetWindowTextW(app->playButton, app->playing ? L"暂停回放" : L"继续回放");
                        invalidateCanvas(app);
                    }
                    break;
                case ID_STEP:
                    KillTimer(app->canvas, TIMER_REPLAY);
                    app->playing = false;
                    SetWindowTextW(app->playButton, L"继续回放");
                    app->replay.stepForward();
                    invalidateCanvas(app);
                    break;
                case ID_RESET:
                    KillTimer(app->canvas, TIMER_REPLAY);
                    app->playing = false;
                    SetWindowTextW(app->playButton, L"自动回放");
                    app->replay.stepBack();
                    invalidateCanvas(app);
                    break;
                case 8:
                    KillTimer(app->canvas, TIMER_REPLAY);
                    app->playing = false;
                    SetWindowTextW(app->playButton, L"自动回放");
                    app->replay.reset();
                    invalidateCanvas(app);
                    break;
                case ID_ALGORITHM:
                    if (HIWORD(wParam) == CBN_SELCHANGE) updateButtons(app);
                    break;
                case ID_TERRAIN:
                    if (HIWORD(wParam) == CBN_SELCHANGE) {
                        app->brush = static_cast<int>(SendMessageW(app->terrainBox, CB_GETCURSEL, 0, 0));
                        clearSearch(app, L"已切换画笔，请重新寻路。");
                    }
                    break;
                default:
                    break;
            }
            return 0;
        case WM_SIZE:
            if (app && app->canvas) {
                MoveWindow(app->canvas, 0, 110, LOWORD(lParam), HIWORD(lParam) - 110, TRUE);
            }
            return 0;
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
            info->ptMinTrackSize.x = 900;
            info->ptMinTrackSize.y = 560;
            return 0;
        }
        case WM_DESTROY:
            KillTimer(app->canvas, TIMER_REPLAY);
            PostQuitMessage(0);
            return 0;
        case WM_NCDESTROY:
            delete app;
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            break;
        default:
            break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    WNDCLASSW canvasClass{};
    canvasClass.lpfnWndProc = canvasProc;
    canvasClass.hInstance = instance;
    canvasClass.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    canvasClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    canvasClass.lpszClassName = L"CampusCanvas";
    RegisterClassW(&canvasClass);

    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(COLOR_BTNFACE + 1));
    windowClass.lpszClassName = L"CampusRobotWindow";
    RegisterClassW(&windowClass);

    const bool smokeTest = wcsstr(GetCommandLineW(), L"--smoke-test") != nullptr;
    HWND window = CreateWindowW(L"CampusRobotWindow", L"校园配送机器人寻路系统 · 图形版",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 760,
        nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    ShowWindow(window, smokeTest ? SW_HIDE : showCommand);
    UpdateWindow(window);
    if (smokeTest) {
        App* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        std::string validationError;
        if (!app || !app->canvas || !app->map.isValid(validationError)) return 2;
        startSearch(app);
        if (!app->result.found || app->replay.frameCount() != app->result.expandedNodes) return 3;
        while (app->replay.stepForward()) {}
        HDC dc = GetDC(app->canvas);
        RECT client{};
        GetClientRect(app->canvas, &client);
        HDC memory = CreateCompatibleDC(dc);
        HBITMAP bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
        HGDIOBJ oldBitmap = SelectObject(memory, bitmap);
        drawMap(app, memory, client);
        // 检查离屏画布确实输出了多种颜色，防止“绘制成功但画面为空”的假通过。
        std::set<COLORREF> pixelColors;
        for (int y = 1; y < client.bottom; y += 7) {
            for (int x = 1; x < client.right; x += 7) pixelColors.insert(GetPixel(memory, x, y));
        }
        SelectObject(memory, oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(memory);
        ReleaseDC(app->canvas, dc);
        if (pixelColors.size() < 3) return 4;
        PostMessageW(window, WM_CLOSE, 0, 0);
    }
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return static_cast<int>(message.wParam);
}
