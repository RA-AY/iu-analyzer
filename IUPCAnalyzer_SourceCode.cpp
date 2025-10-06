/*
 * IU PC Analyzer - Real-Time System Monitoring Tool
 *
 * Copyright (c) 2025 ideauseful.com
 *
 * MIT License
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * Website: https://ideauseful.com
 * Version: 1.0
 * Build Date: October 2025
 */

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <vector>
#include <intrin.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "PowrProf.lib")
#pragma comment(lib, "wbemuuid.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define IDT_TIMER1 1001
#define ID_PROGRESS_PHYSICAL 2001
#define ID_PROGRESS_BATTERY 2002
#define ID_PROGRESS_CPU 2003

HWND hwndMain;
HWND hwndProgressPhys, hwndProgressBattery, hwndProgressCPU;
HWND hwndTotalPhys, hwndUsedPhys, hwndAvailPhys, hwndPercentPhys;
HWND hwndBatteryStatus, hwndBatteryPercent, hwndBatteryTime;
HWND hwndDriveInfo;
HWND hwndComputerInfo, hwndProcessorInfo, hwndCPUUsage, hwndCPUTemp;
HWND hwndSystemModel;

struct DriveInfo {
    std::string name;
    DWORDLONG total;
    DWORDLONG free;
    int percentFree;
};

// For CPU usage calculation
static ULONGLONG lastCPU = 0, lastSysCPU = 0, lastUserCPU = 0;
static int numProcessors = 0;
static HANDLE self;

std::string FormatBytes(DWORDLONG bytes) {
    double gb = bytes / (1024.0 * 1024.0 * 1024.0);
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << gb << " GB";
    return oss.str();
}

std::string FormatTime(int seconds) {
    if (seconds < 0) return "Calculating...";
    int hours = seconds / 3600;
    int mins = (seconds % 3600) / 60;
    std::ostringstream oss;
    oss << hours << "h " << mins << "m";
    return oss.str();
}

std::string GetProcessorName() {
    int cpuInfo[4] = {-1};
    char cpuBrandString[0x40];
    memset(cpuBrandString, 0, sizeof(cpuBrandString));

    __cpuid(cpuInfo, 0x80000000);
    unsigned int nExIds = cpuInfo[0];

    for (unsigned int i = 0x80000000; i <= nExIds && i <= 0x80000004; ++i) {
        __cpuid(cpuInfo, i);
        if (i == 0x80000002)
            memcpy(cpuBrandString, cpuInfo, sizeof(cpuInfo));
        else if (i == 0x80000003)
            memcpy(cpuBrandString + 16, cpuInfo, sizeof(cpuInfo));
        else if (i == 0x80000004)
            memcpy(cpuBrandString + 32, cpuInfo, sizeof(cpuInfo));
    }

    std::string result(cpuBrandString);
    // Trim leading spaces
    size_t start = result.find_first_not_of(" ");
    if (start != std::string::npos)
        result = result.substr(start);

    return result.empty() ? "Unknown Processor" : result;
}

std::string GetSystemModel() {
    std::string model = "Unknown";
    HKEY hKey;

    // Try to get from registry
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\SystemInformation", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char buffer[256];
        DWORD bufferSize = sizeof(buffer);
        if (RegQueryValueExA(hKey, "SystemProductName", NULL, NULL, (LPBYTE)buffer, &bufferSize) == ERROR_SUCCESS) {
            model = buffer;
        }
        RegCloseKey(hKey);
    }

    // Alternative: Try manufacturer and model separately
    if (model == "Unknown") {
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            char manufacturer[256], productName[256];
            DWORD size1 = sizeof(manufacturer), size2 = sizeof(productName);

            bool hasMfr = (RegQueryValueExA(hKey, "SystemManufacturer", NULL, NULL, (LPBYTE)manufacturer, &size1) == ERROR_SUCCESS);
            bool hasProd = (RegQueryValueExA(hKey, "SystemProductName", NULL, NULL, (LPBYTE)productName, &size2) == ERROR_SUCCESS);

            if (hasMfr && hasProd) {
                model = std::string(manufacturer) + " " + std::string(productName);
            } else if (hasProd) {
                model = productName;
            } else if (hasMfr) {
                model = manufacturer;
            }

            RegCloseKey(hKey);
        }
    }

    return model;
}

void InitCPUUsage() {
    SYSTEM_INFO sysInfo;
    FILETIME ftime, fsys, fuser;

    GetSystemInfo(&sysInfo);
    numProcessors = sysInfo.dwNumberOfProcessors;

    GetSystemTimeAsFileTime(&ftime);
    memcpy(&lastCPU, &ftime, sizeof(FILETIME));

    self = GetCurrentProcess();
    GetProcessTimes(self, &ftime, &ftime, &fsys, &fuser);
    memcpy(&lastSysCPU, &fsys, sizeof(FILETIME));
    memcpy(&lastUserCPU, &fuser, sizeof(FILETIME));
}

double GetCPUUsage() {
    FILETIME ftime, fsys, fuser;
    ULONGLONG now, sys, user;
    double percent;

    GetSystemTimeAsFileTime(&ftime);
    memcpy(&now, &ftime, sizeof(FILETIME));

    GetProcessTimes(self, &ftime, &ftime, &fsys, &fuser);
    memcpy(&sys, &fsys, sizeof(FILETIME));
    memcpy(&user, &fuser, sizeof(FILETIME));

    percent = (double)((sys - lastSysCPU) + (user - lastUserCPU));
    percent /= (now - lastCPU);
    percent /= numProcessors;
    lastCPU = now;
    lastUserCPU = user;
    lastSysCPU = sys;

    return percent * 100.0;
}

std::string GetCPUTemperature() {
    // Note: Getting CPU temperature in Windows without admin rights or special drivers is very difficult
    // This is a placeholder - real temperature requires WMI with proper permissions or hardware monitoring libraries
    return "N/A (Requires admin rights)";
}

std::vector<DriveInfo> GetDriveInfo() {
    std::vector<DriveInfo> drives;
    DWORD drivesMask = GetLogicalDrives();

    for (int i = 0; i < 26; i++) {
        if (drivesMask & (1 << i)) {
            char driveLetter[4] = {char('A' + i), ':', '\\', '\0'};
            UINT driveType = GetDriveTypeA(driveLetter);

            if (driveType == DRIVE_FIXED) {
                ULARGE_INTEGER freeBytesAvail, totalBytes, freeBytes;
                if (GetDiskFreeSpaceExA(driveLetter, &freeBytesAvail, &totalBytes, &freeBytes)) {
                    DriveInfo di;
                    di.name = std::string(1, char('A' + i)) + ":";
                    di.total = totalBytes.QuadPart;
                    di.free = freeBytes.QuadPart;
                    di.percentFree = (int)((freeBytes.QuadPart * 100) / totalBytes.QuadPart);
                    drives.push_back(di);
                }
            }
        }
    }
    return drives;
}

void UpdateSystemInfo() {
    // Update Memory
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);
    GlobalMemoryStatusEx(&memStatus);

    DWORDLONG usedPhys = memStatus.ullTotalPhys - memStatus.ullAvailPhys;

    SetWindowTextA(hwndTotalPhys, ("Total: " + FormatBytes(memStatus.ullTotalPhys)).c_str());
    SetWindowTextA(hwndUsedPhys, ("Used: " + FormatBytes(usedPhys)).c_str());
    SetWindowTextA(hwndAvailPhys, ("Available: " + FormatBytes(memStatus.ullAvailPhys)).c_str());
    SetWindowTextA(hwndPercentPhys, (std::to_string(memStatus.dwMemoryLoad) + "%").c_str());
    SendMessage(hwndProgressPhys, PBM_SETPOS, (WPARAM)memStatus.dwMemoryLoad, 0);

    // Update CPU Usage
    double cpuUsage = GetCPUUsage();
    std::ostringstream cpuText;
    cpuText << "CPU Usage: " << std::fixed << std::setprecision(1) << cpuUsage << "%";
    SetWindowTextA(hwndCPUUsage, cpuText.str().c_str());
    SendMessage(hwndProgressCPU, PBM_SETPOS, (WPARAM)((int)cpuUsage), 0);

    // Update CPU Temperature
    SetWindowTextA(hwndCPUTemp, ("Temperature: " + GetCPUTemperature()).c_str());

    // Update Battery
    SYSTEM_POWER_STATUS sps;
    if (GetSystemPowerStatus(&sps)) {
        std::string batteryStatus;
        std::string batteryTime = "";
        int batteryPercent = sps.BatteryLifePercent;

        if (sps.ACLineStatus == 1) {
            if (batteryPercent >= 100) {
                batteryStatus = "Status: Fully Charged";
            } else {
                batteryStatus = "Status: Charging";
                if (sps.BatteryFullLifeTime != BATTERY_LIFE_UNKNOWN) {
                    int timeToFull = sps.BatteryFullLifeTime - sps.BatteryLifeTime;
                    if (timeToFull > 0) {
                        batteryTime = "Time to full charge: " + FormatTime(timeToFull);
                    }
                }
            }
        } else if (sps.ACLineStatus == 0) {
            batteryStatus = "Status: On Battery (Discharging)";
            if (sps.BatteryLifeTime != BATTERY_LIFE_UNKNOWN) {
                batteryTime = "Remaining: " + FormatTime(sps.BatteryLifeTime);
            }
        } else {
            batteryStatus = "Status: Unknown";
        }

        if (batteryPercent == 255) {
            batteryPercent = 0;
            SetWindowTextA(hwndBatteryPercent, "Battery: Not detected");
        } else {
            SetWindowTextA(hwndBatteryPercent, ("Battery Level: " + std::to_string(batteryPercent) + "%").c_str());
            SendMessage(hwndProgressBattery, PBM_SETPOS, (WPARAM)batteryPercent, 0);
        }

        SetWindowTextA(hwndBatteryStatus, batteryStatus.c_str());
        SetWindowTextA(hwndBatteryTime, batteryTime.c_str());
    }

    // Update Drives
    std::vector<DriveInfo> drives = GetDriveInfo();
    std::ostringstream driveText;
    for (size_t i = 0; i < drives.size(); i++) {
        driveText << drives[i].name << "  Total: " << FormatBytes(drives[i].total)
                  << "  |  Free: " << FormatBytes(drives[i].free)
                  << " (" << drives[i].percentFree << "%)";
        if (i < drives.size() - 1) driveText << "\r\n";
    }
    SetWindowTextA(hwndDriveInfo, driveText.str().c_str());
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE: {
            // Initialize CPU usage tracking
            InitCPUUsage();

            // Get system info
            SYSTEM_INFO si;
            GetSystemInfo(&si);
            char computerName[MAX_COMPUTERNAME_LENGTH + 1];
            DWORD size = sizeof(computerName);
            GetComputerNameA(computerName, &size);

            std::string processorName = GetProcessorName();
            std::string systemModel = GetSystemModel();

            // Create fonts
            HFONT hFontTitle = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

            HFONT hFontNormal = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

            HFONT hFontSmall = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

            HFONT hFontPercent = CreateFontA(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

            // Title
            HWND hwndTitle = CreateWindowA("STATIC", "IU PC ANALYZER",
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                10, 10, 760, 30, hwnd, NULL, NULL, NULL);
            SendMessage(hwndTitle, WM_SETFONT, (WPARAM)hFontTitle, TRUE);

            // System Model
            hwndSystemModel = CreateWindowA("STATIC", ("Model: " + systemModel).c_str(),
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                10, 45, 760, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndSystemModel, WM_SETFONT, (WPARAM)hFontSmall, TRUE);

            // Computer info
            std::string info = "Computer: " + std::string(computerName) + " | Processors: " + std::to_string(si.dwNumberOfProcessors) + " | 64-bit System";
            hwndComputerInfo = CreateWindowA("STATIC", info.c_str(),
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                10, 68, 760, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndComputerInfo, WM_SETFONT, (WPARAM)hFontSmall, TRUE);

            // Processor Info
            hwndProcessorInfo = CreateWindowA("STATIC", ("CPU: " + processorName).c_str(),
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                20, 95, 740, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndProcessorInfo, WM_SETFONT, (WPARAM)hFontSmall, TRUE);

            // CPU Usage and Temperature
            int yPos = 120;

            HWND hwndGroupCPU = CreateWindowA("BUTTON", "Processor",
                WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                20, yPos, 740, 90, hwnd, NULL, NULL, NULL);
            SendMessage(hwndGroupCPU, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndCPUUsage = CreateWindowA("STATIC", "CPU Usage: 0%",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 25, 200, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndCPUUsage, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndCPUTemp = CreateWindowA("STATIC", "Temperature: N/A",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 50, 300, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndCPUTemp, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndProgressCPU = CreateWindowExA(0, PROGRESS_CLASS, NULL,
                WS_VISIBLE | WS_CHILD | PBS_SMOOTH,
                250, yPos + 25, 480, 25, hwnd, (HMENU)ID_PROGRESS_CPU, NULL, NULL);
            SendMessage(hwndProgressCPU, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

            // Physical Memory Group
            yPos += 100;
            HWND hwndGroupPhys = CreateWindowA("BUTTON", "Physical Memory (RAM)",
                WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                20, yPos, 740, 120, hwnd, NULL, NULL, NULL);
            SendMessage(hwndGroupPhys, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndTotalPhys = CreateWindowA("STATIC", "Total: 0.00 GB",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 25, 250, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndTotalPhys, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndUsedPhys = CreateWindowA("STATIC", "Used: 0.00 GB",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 50, 250, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndUsedPhys, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndAvailPhys = CreateWindowA("STATIC", "Available: 0.00 GB",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 75, 250, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndAvailPhys, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndPercentPhys = CreateWindowA("STATIC", "0%",
                WS_VISIBLE | WS_CHILD | SS_RIGHT,
                690, yPos + 23, 50, 25, hwnd, NULL, NULL, NULL);
            SendMessage(hwndPercentPhys, WM_SETFONT, (WPARAM)hFontPercent, TRUE);

            hwndProgressPhys = CreateWindowExA(0, PROGRESS_CLASS, NULL,
                WS_VISIBLE | WS_CHILD | PBS_SMOOTH,
                320, yPos + 25, 360, 25, hwnd, (HMENU)ID_PROGRESS_PHYSICAL, NULL, NULL);
            SendMessage(hwndProgressPhys, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

            // Battery Group
            yPos += 130;
            HWND hwndGroupBatt = CreateWindowA("BUTTON", "Battery Status",
                WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                20, yPos, 740, 120, hwnd, NULL, NULL, NULL);
            SendMessage(hwndGroupBatt, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndBatteryPercent = CreateWindowA("STATIC", "Battery Level: 0%",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 25, 250, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndBatteryPercent, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndBatteryStatus = CreateWindowA("STATIC", "Status: Checking...",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 50, 300, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndBatteryStatus, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndBatteryTime = CreateWindowA("STATIC", "",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 75, 300, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndBatteryTime, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndProgressBattery = CreateWindowExA(0, PROGRESS_CLASS, NULL,
                WS_VISIBLE | WS_CHILD | PBS_SMOOTH,
                320, yPos + 25, 420, 25, hwnd, (HMENU)ID_PROGRESS_BATTERY, NULL, NULL);
            SendMessage(hwndProgressBattery, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

            // Hard Drives Group
            yPos += 130;
            HWND hwndGroupDrives = CreateWindowA("BUTTON", "Hard Drives",
                WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                20, yPos, 740, 100, hwnd, NULL, NULL, NULL);
            SendMessage(hwndGroupDrives, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            hwndDriveInfo = CreateWindowA("STATIC", "Loading...",
                WS_VISIBLE | WS_CHILD | SS_LEFT,
                40, yPos + 25, 700, 60, hwnd, NULL, NULL, NULL);
            SendMessage(hwndDriveInfo, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            // Status text
            yPos += 110;
            HWND hwndStatus = CreateWindowA("STATIC", "Refreshing every 0.5 seconds...",
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                10, yPos, 760, 20, hwnd, NULL, NULL, NULL);
            SendMessage(hwndStatus, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

            // Start timer
            SetTimer(hwnd, IDT_TIMER1, 500, NULL);
            UpdateSystemInfo();
            break;
        }

        case WM_TIMER: {
            if (wParam == IDT_TIMER1) {
                UpdateSystemInfo();
            }
            break;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = (HDC)wParam;
            SetBkColor(hdcStatic, GetSysColor(COLOR_WINDOW));
            SetTextColor(hdcStatic, GetSysColor(COLOR_WINDOWTEXT));
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        }

        case WM_CLOSE:
            DestroyWindow(hwnd);
            break;

        case WM_DESTROY:
            KillTimer(hwnd, IDT_TIMER1);
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "IUPCAnalyzerClass";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassExA(&wc)) {
        MessageBoxA(NULL, "Window Registration Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    hwndMain = CreateWindowExA(
        0,
        "IUPCAnalyzerClass",
        "IU PC Analyzer - System Monitor",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 720,
        NULL, NULL, hInstance, NULL);

    if (hwndMain == NULL) {
        MessageBoxA(NULL, "Window Creation Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(hwndMain, nCmdShow);
    UpdateWindow(hwndMain);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return msg.wParam;
}
