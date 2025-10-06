# IU PC Analyzer
### Real-Time System Monitoring Tool

**Developed by:** ideauseful.com
**Version:** 1.0
**Build Date:** October 2025
**Platform:** Windows 64-bit

---

## Overview

IU PC Analyzer is a comprehensive, real-time system monitoring tool for Windows that provides detailed information about your computer's hardware and performance metrics.

---

## Features

### System Information
- **Computer Model** - Displays manufacturer and model name
- **Computer Name** - Shows your PC's network name
- **Processor Count** - Number of CPU cores/threads
- **System Architecture** - 64-bit system detection

### Processor Monitoring
- **CPU Name** - Full processor brand and model (e.g., Intel Core i7-9750H)
- **CPU Usage** - Real-time CPU utilization percentage with visual progress bar
- **CPU Temperature** - Requires administrator rights (shows N/A in normal mode)

### Memory (RAM) Monitoring
- **Total Physical Memory** - Total installed RAM
- **Used Memory** - Currently utilized RAM
- **Available Memory** - Free RAM available
- **Memory Usage %** - Percentage of RAM in use with progress bar
- **Auto-refresh** - Updates every 0.5 seconds

### Battery Status
- **Battery Level** - Current charge percentage with progress bar
- **Charging Status** - Shows if AC adapter is connected
- **Battery State** - Charging, Discharging, or Fully Charged
- **Time Remaining** - Estimated battery life when on battery power
- **Time to Full Charge** - Estimated time until fully charged (when charging)

### Hard Drive Information
- **All Fixed Drives** - Displays all internal hard drives (C:, D:, etc.)
- **Total Capacity** - Total drive size in GB
- **Free Space** - Available storage space in GB
- **Free Space %** - Percentage of free space on each drive

---

## System Requirements

- **Operating System:** Windows 7 or later (64-bit)
- **RAM:** Minimum 512 MB
- **Display:** 800x720 minimum resolution
- **Additional:** No administrator rights required for basic features

---

## Installation

1. Extract all files to a folder of your choice
2. Double-click `IUPCAnalyzer.exe` to run
3. No installation required - fully portable application

---

## Usage

Simply run the executable file. The application will:
- Display all system information immediately
- Update memory, CPU, battery, and drive information every 0.5 seconds
- Show real-time progress bars for visual monitoring
- Remain in a compact window that can be moved anywhere on screen

**To Exit:** Click the X button on the window title bar

---

## Features Details

### CPU Temperature Note
CPU temperature monitoring requires special hardware access that Windows restricts for security reasons. To enable temperature monitoring, you would need:
- Administrator privileges
- Third-party hardware monitoring libraries (like OpenHardwareMonitor)
- WMI (Windows Management Instrumentation) with elevated permissions

The current version displays "N/A (Requires admin rights)" for temperature to maintain compatibility without requiring administrator access.

### Battery Detection
If no battery is detected (desktop PC), the battery section will show "Battery: Not detected"

### Drive Detection
Only fixed internal drives are displayed. Network drives, USB drives, and removable media are excluded for performance reasons.

---

## Technical Specifications

- **Language:** C++
- **Compiler:** MinGW-w64 GCC 15.2.0
- **GUI Framework:** Win32 API
- **Libraries Used:**
  - Windows.h (System API)
  - commctrl.h (Common Controls)
  - PowrProf.lib (Power Management)
- **Refresh Rate:** 500ms (0.5 seconds)
- **Executable Size:** ~940 KB
- **Dependencies:** None (fully standalone)

---

## Source Code

The complete C++ source code is included:
- **File:** `IUPCAnalyzer_SourceCode.cpp`
- **License:** Free to use and modify
- **Compilation:** Requires MinGW-w64 or compatible C++ compiler

### To Compile from Source:
```bash
g++ -O2 -s -o IUPCAnalyzer.exe IUPCAnalyzer_SourceCode.cpp -mwindows -lcomctl32 -lPowrProf -static-libgcc -static-libstdc++
```

---

## File Contents

```
IU_PC_Analyzer_by_ideauseful.com/
├── IUPCAnalyzer.exe                    (Executable - 940 KB)
├── IUPCAnalyzer_SourceCode.cpp         (Complete source code with copyright)
├── LICENSE                             (MIT License)
└── README.md                           (This documentation)
```

---

## Troubleshooting

**Problem:** Application won't start
**Solution:** Ensure you have Windows 7 or later (64-bit). Try running as administrator.

**Problem:** Temperature shows N/A
**Solution:** This is normal. Temperature monitoring requires admin rights and special drivers.

**Problem:** Battery information not showing
**Solution:** This is normal for desktop PCs without batteries.

**Problem:** Text appears blurry
**Solution:** The application uses ClearType font rendering. Check Windows ClearType settings.

---

## Privacy & Security

- **No Internet Connection Required** - Works completely offline
- **No Data Collection** - Does not transmit any information
- **No Registry Changes** - Fully portable, no system modifications
- **No Admin Rights Needed** - Runs with standard user permissions
- **Open Source** - Full source code provided for transparency

---

## Updates & Support

For updates, support, or more tools:
**Visit:** ideauseful.com

---

## Credits

**Developed by:** ideauseful.com
**Development Date:** October 2025
**Development Tool:** MinGW-w64 with Win32 API

---

## License

**MIT License**

Copyright (c) 2025 ideauseful.com

This software is licensed under the MIT License. You may:
- Use the software freely for personal and commercial purposes
- Modify the source code
- Redistribute the software
- Sublicense and sell copies

See the `LICENSE` file for complete terms and conditions.

**Attribution to ideauseful.com is appreciated but not required.**

---

## Version History

**Version 1.0 (October 2025)**
- Initial release
- Real-time memory monitoring
- CPU usage tracking
- Battery status with charge time estimation
- Hard drive space monitoring
- System information display
- Processor details
- Computer model detection

---

**Thank you for using IU PC Analyzer!**

For more useful tools and utilities, visit **ideauseful.com**
