#define WIN32_LEAN_AND_MEAN
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <sstream>
#include <iomanip>

#include "Compressor.h"
#include "RLECompressor.h"
#include "XORCompressor.h"
#include "LZWCompressor.h"

// ID definitions
#define ID_BTN_BROWSE_IN  101
#define ID_BTN_BROWSE_OUT 102
#define ID_BTN_PROCESS    103
#define ID_EDIT_IN        104
#define ID_EDIT_OUT       105
#define ID_COMBO_METHOD   106
#define ID_PROGRESS       107
#define ID_STATUS         108
#define ID_GRP_FILES      200
#define ID_GRP_SETTINGS   201
#define ID_RADIO_COMP     110
#define ID_RADIO_DECOMP   111

// Global variables
HWND hEditIn, hEditOut, hCombo, hProgress, hStatus, hBtnProcess;
HWND hRadioComp, hRadioDecomp;
std::vector<Compressor*> compressors;
HFONT hFontNormal, hFontBold, hFontFooter;

// Threading
std::atomic<bool> isProcessing(false);

// Formatting helpers
std::string FormatBytes(long long bytes) {
    const char* suffixes[] = {"B", "KB", "MB", "GB"};
    int s = 0;
    double count = (double)bytes;
    while (count >= 1024 && s < 3) {
        s++;
        count /= 1024;
    }
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << count << " " << suffixes[s];
    return ss.str();
}

void DoCompression(int methodIndex, bool compressMode, std::string inFile, std::string outFile, HWND hWnd) {
    isProcessing = true;
    Compressor* comp = compressors[methodIndex];

    auto start = std::chrono::high_resolution_clock::now();

    auto callback = [hWnd](long long processed, long long total) {
        int percent = (total > 0) ? (int)((processed * 100) / total) : 0;
        PostMessage(hWnd, WM_USER + 1, (WPARAM)percent, 0);
    };

    bool result = false;
    if (compressMode) {
        result = comp->compress(inFile, outFile, callback);
    } else {
        result = comp->decompress(inFile, outFile, callback);
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    std::string msg = result ? "Success! Time: " + std::to_string(elapsed.count()) + "s" : "Failed.";
    
    if (result && compressMode) {
        std::ifstream in(inFile, std::ios::binary | std::ios::ate);
        std::ifstream out(outFile, std::ios::binary | std::ios::ate);
        long long inSize = in.tellg();
        long long outSize = out.tellg();
        msg += " | Ratio: " + std::to_string((1.0 - (double)outSize/inSize)*100.0) + "%";
    }

    char* msgCopy = new char[msg.length() + 1];
    strcpy(msgCopy, msg.c_str());
    PostMessage(hWnd, WM_USER + 2, (WPARAM)msgCopy, 0);

    isProcessing = false;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        {
            // Modern Fonts
            hFontNormal = CreateFont(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            hFontBold = CreateFont(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            hFontFooter = CreateFont(14, 0, 0, 0, FW_LIGHT, TRUE, FALSE, FALSE, ANSI_CHARSET, 
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            // --- File Selection Section ---
            CreateWindow("BUTTON", "File Selection", WS_VISIBLE | WS_CHILD | BS_GROUPBOX, 
                10, 10, 460, 90, hWnd, (HMENU)ID_GRP_FILES, NULL, NULL);

            CreateWindow("STATIC", "Input:", WS_VISIBLE | WS_CHILD, 20, 35, 50, 20, hWnd, NULL, NULL, NULL);
            hEditIn = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL, 
                70, 32, 340, 24, hWnd, (HMENU)ID_EDIT_IN, NULL, NULL);
            CreateWindow("BUTTON", "Browse", WS_VISIBLE | WS_CHILD, 420, 32, 40, 24, hWnd, (HMENU)ID_BTN_BROWSE_IN, NULL, NULL);

            CreateWindow("STATIC", "Output:", WS_VISIBLE | WS_CHILD, 20, 65, 50, 20, hWnd, NULL, NULL, NULL);
            hEditOut = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL, 
                70, 62, 340, 24, hWnd, (HMENU)ID_EDIT_OUT, NULL, NULL);
            CreateWindow("BUTTON", "Browse", WS_VISIBLE | WS_CHILD, 420, 62, 40, 24, hWnd, (HMENU)ID_BTN_BROWSE_OUT, NULL, NULL);

            // --- Settings Section ---
            CreateWindow("BUTTON", "Compression Settings", WS_VISIBLE | WS_CHILD | BS_GROUPBOX, 
                10, 110, 460, 70, hWnd, (HMENU)ID_GRP_SETTINGS, NULL, NULL);

            CreateWindow("STATIC", "Method:", WS_VISIBLE | WS_CHILD, 20, 135, 60, 20, hWnd, NULL, NULL, NULL);
            hCombo = CreateWindow("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST, 
                80, 132, 180, 100, hWnd, (HMENU)ID_COMBO_METHOD, NULL, NULL);
            
            hRadioComp = CreateWindow("BUTTON", "Compress", WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON | WS_GROUP, 
                290, 132, 80, 20, hWnd, (HMENU)ID_RADIO_COMP, NULL, NULL);
            hRadioDecomp = CreateWindow("BUTTON", "Decompress", WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON, 
                380, 132, 85, 20, hWnd, (HMENU)ID_RADIO_DECOMP, NULL, NULL);
            SendMessage(hRadioComp, BM_SETCHECK, BST_CHECKED, 0);

            // --- Action Section ---
            hBtnProcess = CreateWindow("BUTTON", "START PROCESSING", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 
                10, 195, 460, 40, hWnd, (HMENU)ID_BTN_PROCESS, NULL, NULL);

            hProgress = CreateWindowEx(0, PROGRESS_CLASS, NULL, WS_CHILD | WS_VISIBLE, 
                10, 245, 460, 20, hWnd, (HMENU)ID_PROGRESS, NULL, NULL);

            hStatus = CreateWindow("STATIC", "Ready to compress.", WS_VISIBLE | WS_CHILD | SS_CENTERIMAGE | SS_CENTER, 
                10, 270, 460, 20, hWnd, (HMENU)ID_STATUS, NULL, NULL);

            // --- Footer ---
            HWND hFooter = CreateWindow("STATIC", "Developer: ShaheelHassan | Made with Love", WS_VISIBLE | WS_CHILD | SS_CENTER, 
                10, 305, 460, 20, hWnd, NULL, NULL, NULL);

            // Apply Fonts & Theme
            EnumChildWindows(hWnd, [](HWND hChild, LPARAM lParam) -> BOOL {
                SendMessage(hChild, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
                SetWindowTheme(hChild, L"Explorer", NULL); // Enable Visual Styles
                return TRUE;
            }, 0);
            
            SendMessage(hBtnProcess, WM_SETFONT, (WPARAM)hFontBold, TRUE);
            SendMessage(hFooter, WM_SETFONT, (WPARAM)hFontFooter, TRUE);

            // Init Combo
            for (auto* c : compressors) {
                SendMessage(hCombo, CB_ADDSTRING, 0, (LPARAM)c->getName().c_str());
            }
            SendMessage(hCombo, CB_SETCURSEL, 0, 0);
        }
        break;
    
    case WM_COMMAND:
        {
            int id = LOWORD(wParam);
            if (id == ID_BTN_BROWSE_IN) {
                char buffer[MAX_PATH] = "";
                OPENFILENAME ofn = {0};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hWnd;
                ofn.lpstrFile = buffer;
                ofn.nMaxFile = MAX_PATH;
                ofn.lpstrFilter = "All Files\0*.*\0";
                ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
                if (GetOpenFileName(&ofn)) {
                    SetWindowText(hEditIn, buffer);
                    std::string in = buffer;
                    std::string out = in + (SendMessage(hRadioComp, BM_GETCHECK, 0, 0) ? ".cmp" : ".out");
                    SetWindowText(hEditOut, out.c_str());
                }
            }
            else if (id == ID_BTN_BROWSE_OUT) {
                char buffer[MAX_PATH] = "";
                OPENFILENAME ofn = {0};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hWnd;
                ofn.lpstrFile = buffer;
                ofn.nMaxFile = MAX_PATH;
                ofn.Flags = OFN_OVERWRITEPROMPT;
                if (GetSaveFileName(&ofn)) {
                    SetWindowText(hEditOut, buffer);
                }
            }
            else if (id == ID_BTN_PROCESS) {
                if (isProcessing) return 0;
                
                char inPath[MAX_PATH];
                char outPath[MAX_PATH];
                GetWindowText(hEditIn, inPath, MAX_PATH);
                GetWindowText(hEditOut, outPath, MAX_PATH);
                int method = SendMessage(hCombo, CB_GETCURSEL, 0, 0);
                bool comp = (SendMessage(hRadioComp, BM_GETCHECK, 0, 0) == BST_CHECKED);

                if (strlen(inPath) == 0 || strlen(outPath) == 0) {
                    MessageBox(hWnd, "Please select paths.", "Error", MB_ICONERROR);
                    return 0;
                }

                EnableWindow(hBtnProcess, FALSE);
                SetWindowText(hStatus, "Processing...");
                SendMessage(hProgress, PBM_SETPOS, 0, 0);

                std::string sIn = inPath;
                std::string sOut = outPath;
                std::thread([method, comp, sIn, sOut, hWnd](){
                    DoCompression(method, comp, sIn, sOut, hWnd);
                }).detach();
            }
        }
        break;

    case WM_CTLCOLORSTATIC:
        {
            HDC hdcStatic = (HDC)wParam;
            SetBkColor(hdcStatic, GetSysColor(COLOR_WINDOW));
            return (INT_PTR)GetSysColorBrush(COLOR_WINDOW);
        }

    case WM_USER + 1:
        SendMessage(hProgress, PBM_SETPOS, wParam, 0);
        break;

    case WM_USER + 2:
        {
            char* msg = (char*)wParam;
            SetWindowText(hStatus, msg);
            delete[] msg;
            EnableWindow(hBtnProcess, TRUE);
            MessageBox(hWnd, "Operation Complete", "Info", MB_OK);
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); // White background typically
    wc.lpszClassName = "CompressionToolClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassEx(&wc);

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    compressors.push_back(new RLECompressor());
    compressors.push_back(new XORCompressor());
    compressors.push_back(new LZWCompressor());

    int w = 500;
    int h = 380;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hWnd = CreateWindow("CompressionToolClass", "Mini File Compressor", 
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        x, y, w, h, NULL, NULL, hInstance, NULL);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (!IsDialogMessage(hWnd, &msg)) { // Enable tab navigation
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    for(auto* c : compressors) delete c;
    return (int)msg.wParam;
}
