#include <chrono>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
#include <iostream>
#include <sys/sysinfo.h>
#endif

static std::wstring formatBytes(unsigned long long bytes) {
    const wchar_t* suffixes[] = {L"B", L"KB", L"MB", L"GB", L"TB"};
    size_t index = 0;
    long double count = static_cast<long double>(bytes);

    while (count >= 1024.0L && index < (sizeof(suffixes) / sizeof(suffixes[0])) - 1) {
        count /= 1024.0L;
        ++index;
    }

    std::wostringstream out;
    out << std::fixed << std::setprecision(2) << count << L' ' << suffixes[index];
    return out.str();
}

#ifdef _WIN32
static std::wstring getMemoryStatusText() {
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(memInfo);
    if (!GlobalMemoryStatusEx(&memInfo)) {
        return L"Unable to query memory status.";
    }

    unsigned long long totalPhysical = memInfo.ullTotalPhys;
    unsigned long long availablePhysical = memInfo.ullAvailPhys;
    unsigned long long usedPhysical = totalPhysical - availablePhysical;
    unsigned long long totalVirtual = memInfo.ullTotalVirtual;
    unsigned long long availableVirtual = memInfo.ullAvailVirtual;
    unsigned long long usedVirtual = totalVirtual - availableVirtual;
    unsigned int memoryLoad = memInfo.dwMemoryLoad;

    std::wostringstream out;
    out << L"SYSTEM MEMORY USAGE\r\n";
    out << L"===================\r\n";
    out << L"Physical memory:\r\n";
    out << L"  Total:     " << formatBytes(totalPhysical) << L"\r\n";
    out << L"  Used:      " << formatBytes(usedPhysical) << L"\r\n";
    out << L"  Available: " << formatBytes(availablePhysical) << L"\r\n";
    out << L"  Load:      " << memoryLoad << L"%\r\n\r\n";
    out << L"Virtual memory:\r\n";
    out << L"  Total:     " << formatBytes(totalVirtual) << L"\r\n";
    out << L"  Used:      " << formatBytes(usedVirtual) << L"\r\n";
    out << L"  Available: " << formatBytes(availableVirtual) << L"\r\n";
    return out.str();
}

static std::wstring g_memoryText;

static void updateMemoryText() {
    g_memoryText = getMemoryStatusText();
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            SetTimer(hwnd, 1, 1000, nullptr);
            updateMemoryText();
            return 0;
        case WM_TIMER:
            updateMemoryText();
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT clientRect;
            GetClientRect(hwnd, &clientRect);
            SetBkMode(hdc, TRANSPARENT);
            DrawTextW(hdc, g_memoryText.c_str(), static_cast<int>(g_memoryText.size()), &clientRect,
                      DT_LEFT | DT_TOP | DT_WORDBREAK);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}

static int runGui() {
    const wchar_t CLASS_NAME[] = L"MemoryMonitorWindowClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassW(&wc)) {
        return 1;
    }

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Memory Monitor",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        560,
        360,
        nullptr,
        nullptr,
        wc.hInstance,
        nullptr
    );

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}

#else
static void printMemoryUsage() {
    struct sysinfo info;
    if (sysinfo(&info) != 0) {
        std::cerr << "Unable to query memory status." << std::endl;
        return;
    }

    unsigned long long totalPhysical = static_cast<unsigned long long>(info.totalram) * info.mem_unit;
    unsigned long long availablePhysical = static_cast<unsigned long long>(info.freeram) * info.mem_unit;
    unsigned long long usedPhysical = totalPhysical - availablePhysical;
    unsigned long long totalVirtual = (static_cast<unsigned long long>(info.totalram) + static_cast<unsigned long long>(info.totalswap)) * info.mem_unit;
    unsigned long long availableVirtual = (static_cast<unsigned long long>(info.freeram) + static_cast<unsigned long long>(info.freeswap)) * info.mem_unit;
    unsigned long long usedVirtual = totalVirtual - availableVirtual;
    unsigned int memoryLoad = totalPhysical == 0 ? 0 : static_cast<unsigned int>((usedPhysical * 100) / totalPhysical);

    std::cout << "SYSTEM MEMORY USAGE" << std::endl;
    std::cout << "===================" << std::endl;
    std::cout << "Physical memory:" << std::endl;
    std::cout << "  Total:     " << std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(formatBytes(totalPhysical)) << std::endl;
    std::cout << "  Used:      " << std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(formatBytes(usedPhysical)) << std::endl;
    std::cout << "  Available: " << std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(formatBytes(availablePhysical)) << std::endl;
    std::cout << "  Load:      " << memoryLoad << "%" << std::endl;
    std::cout << std::endl;
    std::cout << "Virtual memory:" << std::endl;
    std::cout << "  Total:     " << std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(formatBytes(totalVirtual)) << std::endl;
    std::cout << "  Used:      " << std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(formatBytes(usedVirtual)) << std::endl;
    std::cout << "  Available: " << std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(formatBytes(availableVirtual)) << std::endl;
}

static int runConsole() {
    while (true) {
        std::system("clear");
        printMemoryUsage();
        std::cout << std::endl << "Press Ctrl+C to quit." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    return 0;
}
#endif

int main() {
#ifdef _WIN32
    return runGui();
#else
    return runConsole();
#endif
}
