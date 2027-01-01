#include "injector.hpp"

#include <shellapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <string_view>
#include <thread>

namespace opendrip::injector {
namespace {

constexpr WORD muted = FOREGROUND_INTENSITY;
constexpr WORD normal = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
constexpr WORD outline = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
constexpr WORD status_red = FOREGROUND_RED | FOREGROUND_INTENSITY;
constexpr WORD bar_fill = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
constexpr WORD bar_empty = 0;

const wchar_t* const drip_logo[] = {
    LR"(     _      _         _ _ _       )",
    LR"(  __| |_ __(_)_ __   | (_) |_ ___ )",
    LR"( / _` | '__| | '_ \  | | | __/ _ \)",
    LR"(| (_| | |  | | |_) | | | | ||  __/)",
    LR"( \__,_|_|  |_| .__/  |_|_|\__\___|)",
    LR"(             |_|                  )"
};

class Screen {
public:
    Screen() : input_(GetStdHandle(STD_INPUT_HANDLE)), output_(GetStdHandle(STD_OUTPUT_HANDLE)) {
        available_ = GetConsoleMode(input_, &mode_) && GetConsoleCursorInfo(output_, &cursor_);
        if (!available_) return;
        SetConsoleTitleW(L" ");
        SetConsoleMode(input_, (mode_ | ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT) &
            ~(ENABLE_QUICK_EDIT_MODE | ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT));
        CONSOLE_CURSOR_INFO hidden{cursor_.dwSize, FALSE};
        SetConsoleCursorInfo(output_, &hidden);
        update();
    }
    ~Screen() {
        if (!available_) return;
        SetConsoleMode(input_, mode_);
        SetConsoleCursorInfo(output_, &cursor_);
        SetConsoleTextAttribute(output_, normal);
    }
    bool available() const { return available_; }
    int width() const { return width_; }
    int height() const { return height_; }
    bool update() {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (!GetConsoleScreenBufferInfo(output_, &info)) return false;
        const int width = info.srWindow.Right - info.srWindow.Left + 1;
        const int height = info.srWindow.Bottom - info.srWindow.Top + 1;
        const bool changed = width != width_ || height != height_ ||
            info.srWindow.Left != origin_.X || info.srWindow.Top != origin_.Y;
        width_ = width;
        height_ = height;
        origin_ = {info.srWindow.Left, info.srWindow.Top};
        return changed;
    }
    void clear() const {
        for (int y = 0; y < height_; ++y) {
            DWORD written = 0;
            const COORD at{origin_.X, static_cast<SHORT>(origin_.Y + y)};
            FillConsoleOutputCharacterW(output_, L' ', static_cast<DWORD>(width_), at, &written);
            FillConsoleOutputAttribute(output_, 0, static_cast<DWORD>(width_), at, &written);
        }
    }
    void line(const std::wstring& value, int row, WORD color = normal) const {
        if (row < 0 || row >= height_) return;
        const auto clipped = value.substr(0, static_cast<size_t>(std::max(0, width_ - 2)));
        const COORD at{static_cast<SHORT>(origin_.X + (width_ - static_cast<int>(clipped.size())) / 2),
                       static_cast<SHORT>(origin_.Y + row)};
        SetConsoleCursorPosition(output_, at);
        SetConsoleTextAttribute(output_, color);
        DWORD written = 0;
        WriteConsoleW(output_, clipped.data(), static_cast<DWORD>(clipped.size()), &written, nullptr);
    }
    void message(const std::wstring& value, int first, int rows, WORD color) const {
        auto remaining = value;
        const auto width = static_cast<size_t>(std::max(1, width_ - 6));
        for (int row = 0; row < rows && !remaining.empty(); ++row) {
            auto count = std::min(width, remaining.size());
            if (count < remaining.size()) {
                const auto space = remaining.rfind(L' ', count);
                if (space != std::wstring::npos && space > width / 2) count = space;
            }
            line(remaining.substr(0, count), first + row, color);
            remaining.erase(0, count);
            while (!remaining.empty() && remaining.front() == L' ') remaining.erase(0, 1);
        }
    }
    void logo() const {
        constexpr int logo_width = 34;
        constexpr int logo_rows = static_cast<int>(std::size(drip_logo));
        const int left = origin_.X + std::max(0, (width_ - logo_width) / 2);
        const int top = std::max(0, height_ / 2 - 11);
        for (int y = 0; y < logo_rows; ++y) {
            const int row = top + y;
            if (row >= height_ - 3) break;
            const COORD at{static_cast<SHORT>(left), static_cast<SHORT>(origin_.Y + row)};
            DWORD written = 0;
            FillConsoleOutputCharacterW(output_, L' ', logo_width, at, &written);
            FillConsoleOutputAttribute(output_, 0, logo_width, at, &written);
            const std::wstring text(drip_logo[y]);
            SetConsoleCursorPosition(output_, at);
            SetConsoleTextAttribute(output_, outline);
            WriteConsoleW(output_, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
        }
    }
    void version() const {
        constexpr int logo_width = 34;
        const int row = std::max(0, height_ / 2 - 11) + static_cast<int>(std::size(drip_logo)) + 1;
        const COORD at{static_cast<SHORT>(origin_.X + std::max(0, (width_ - logo_width) / 2) + 34),
                       static_cast<SHORT>(origin_.Y + row)};
        SetConsoleCursorPosition(output_, at);
        SetConsoleTextAttribute(output_, muted);
        DWORD written = 0;
        WriteConsoleW(output_, L"v3.3", 4, &written, nullptr);
    }
    void progress(int value, bool failed) const {
        const int length = std::max(4, width_ - 12);
        const int filled = length * value / 100;
        const COORD at{static_cast<SHORT>(origin_.X + (width_ - length) / 2),
                       static_cast<SHORT>(origin_.Y + std::max(0, height_ - 3))};
        DWORD written = 0;
        // Lower seven-eighths block: almost a full line, leaving a thin gap.
        // Slightly thinner than a full-cell background fill.
        const WORD color = failed ? (FOREGROUND_RED | FOREGROUND_INTENSITY) : bar_fill;
        FillConsoleOutputCharacterW(output_, L'\u2587', static_cast<DWORD>(filled), at, &written);
        FillConsoleOutputAttribute(output_, color, static_cast<DWORD>(filled), at, &written);
        auto rest = at;
        rest.X += static_cast<SHORT>(filled);
        FillConsoleOutputCharacterW(output_, L'\u2587',
                                    static_cast<DWORD>(length - filled), rest, &written);
        FillConsoleOutputAttribute(output_, bar_empty,
                                   static_cast<DWORD>(length - filled), rest, &written);
    }
    std::vector<KEY_EVENT_RECORD> keys() const {
        std::vector<KEY_EVENT_RECORD> result;
        DWORD pending = 0;
        GetNumberOfConsoleInputEvents(input_, &pending);
        while (pending--) {
            INPUT_RECORD input{};
            DWORD count = 0;
            if (!ReadConsoleInputW(input_, &input, 1, &count) || !count) break;
            if (input.EventType == KEY_EVENT && input.Event.KeyEvent.bKeyDown) result.push_back(input.Event.KeyEvent);
        }
        return result;
    }
private:
    HANDLE input_, output_;
    DWORD mode_ = 0;
    CONSOLE_CURSOR_INFO cursor_{};
    COORD origin_{};
    int width_ = 80, height_ = 30;
    bool available_ = false;
};

// Start the WebUI server in the background so the browser can be opened as soon
// as the fake download bar finishes (cold server startup takes a couple of seconds).
DWORD warm_webui(DWORD pid) {
    wchar_t executable[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
    if (!length || length >= std::size(executable)) return 0;
    // Stop stale WebUI server processes from previous runs (possibly bound to an
    // older game PID/old embedded page) so this run's server owns the port.
    {
        const DWORD self = GetCurrentProcessId();
        const auto self_name = std::filesystem::path(executable).filename().wstring();
        if (const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            snapshot != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32W entry{};
            entry.dwSize = sizeof(entry);
            if (Process32FirstW(snapshot, &entry)) {
                do {
                    if (entry.th32ProcessID != self && _wcsicmp(entry.szExeFile, self_name.c_str()) == 0) {
                        if (const HANDLE other = OpenProcess(PROCESS_TERMINATE, FALSE, entry.th32ProcessID)) {
                            TerminateProcess(other, 1);
                            CloseHandle(other);
                        }
                    }
                } while (Process32NextW(snapshot, &entry));
            }
            CloseHandle(snapshot);
        }
    }
    wchar_t local[32768]{};
    const DWORD local_length = GetEnvironmentVariableW(L"LOCALAPPDATA", local, static_cast<DWORD>(std::size(local)));
    if (!local_length || local_length >= std::size(local)) return 0;
    std::wstring command = quote(executable) + L" --webui --serve --port 37689 --pid " + std::to_wstring(pid) +
                           L" --data-dir " + quote(std::wstring(local, local_length) + L"\\DripLite");
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION child{};
    if (!CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, &startup, &child)) return 0;
    const DWORD child_pid = child.dwProcessId;
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    return child_pid;
}

void frame(const Screen& screen, const std::wstring& message, int percent,
           const std::vector<std::wstring>& details, bool failed, bool finished) {
    (void)finished;
    screen.clear();
    screen.logo();
    screen.version();
    if (screen.height() >= 18 && screen.width() >= 48) {
        const int row = std::max(0, screen.height() / 2 - 8) + 12;
        if (row + 2 < screen.height() - 4) {
            for (const auto& detail : details) {
                if (row >= screen.height() - 4) break;
                screen.line(detail, row, muted);
            }
        }
    }
    screen.line(message, screen.height() - 5, status_red);
    screen.progress(percent, failed);
}

struct Job {
    std::mutex mutex;
    Stage stage = Stage::loading;
    std::wstring message = L"Preparing injection...";
    Result result;
    bool done = false;
};

}

int console(Options options) {
    // The console opens the WebUI itself once the fake download finishes; letting
    // run() do it too would open the browser twice.
    options.open = false;
    Screen screen;
    if (!screen.available()) {
        std::fputs("Interactive mode needs a Windows console. Use --list or --pid <PID>.\n", stderr);
        return 1;
    }
    wchar_t temporary[32768]{};
    const auto length = GetTempPathW(static_cast<DWORD>(std::size(temporary)), temporary);
    std::error_code error;
    const auto folder = length && length < std::size(temporary)
        ? std::filesystem::path(temporary) / L"DripLite" / L"injector" : directory() / L"logs";
    std::filesystem::create_directories(folder, error);
    const auto path = folder / (std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64()) + L".log");
    std::ofstream log(path, std::ios::binary);
    if (!log) {
        frame(screen, L"Cannot create the injector log. Check write access to " + folder.wstring(),
              0, {}, true, false);
        while (screen.keys().empty()) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return 1;
    }
    log << "Drip Lite v3.3 injector\nDLL " << utf8(options.dll.wstring()) << '\n' << std::flush;
    const auto open_log = [&] {
        ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    };
    Target selected{options.pid, {}, L"Explicit target PID " + std::to_wstring(options.pid)};
    std::vector<Target> found;
    size_t highlight = 0;
    std::wstring number;
    ULONGLONG next_scan = 0;
    bool redraw = true;
    while (!selected.pid) {
        if (GetTickCount64() >= next_scan) {
            const auto highlighted_pid = found.empty() ? 0 : found[highlight].pid;
            auto next = targets(true);
            const bool changed = found.size() != next.size() ||
                !std::equal(found.begin(), found.end(), next.begin(), [](const Target& a, const Target& b) {
                    return a.pid == b.pid;
                });
            if (changed) number.clear();
            found = std::move(next);
            const auto highlighted = std::find_if(found.begin(), found.end(), [highlighted_pid](const Target& target) {
                return target.pid == highlighted_pid;
            });
            highlight = highlighted == found.end() ? 0 : static_cast<size_t>(highlighted - found.begin());
            next_scan = GetTickCount64() + 1000;
            redraw = true;
            if (found.size() == 1 && number.empty()) { selected = found.front(); break; }
        }
        if (screen.update()) redraw = true;
        if (redraw) {
            std::vector<std::wstring> rows;
            const auto visible = static_cast<size_t>(std::max(1, screen.height() - 21));
            const auto first = highlight >= visible ? highlight - visible + 1 : 0;
            for (size_t index = first; index < found.size() && index < first + visible; ++index) {
                rows.push_back((index == highlight ? L"> " : L"  ") + std::to_wstring(index + 1) +
                    L" | PID " + std::to_wstring(found[index].pid) + L" | " + found[index].title);
            }
            if (found.empty()) rows.push_back(L"Start Minecraft and leave its window open.");
            frame(screen, found.empty() ? L"Waiting for Minecraft..." :
                  L"Select a game with UP / DOWN and ENTER, or type its number: " + number,
                  0, rows, false, false);
            redraw = false;
        }
        for (const auto& key : screen.keys()) {
            if (key.wVirtualKeyCode == 'Q' || key.wVirtualKeyCode == VK_ESCAPE) return 0;
            if (key.wVirtualKeyCode == 'L') open_log();
            if (key.wVirtualKeyCode == VK_UP && highlight > 0) --highlight;
            if (key.wVirtualKeyCode == VK_DOWN && highlight + 1 < found.size()) ++highlight;
            if (key.wVirtualKeyCode == VK_BACK && !number.empty()) number.pop_back();
            if (key.uChar.UnicodeChar >= L'0' && key.uChar.UnicodeChar <= L'9' && number.size() < 8) {
                number.push_back(key.uChar.UnicodeChar);
            }
            if (key.wVirtualKeyCode == VK_RETURN && !found.empty()) {
                if (number.empty()) selected = found[highlight];
                else {
                    const auto index = std::stoul(number);
                    if (index > 0 && index <= found.size()) selected = found[index - 1];
                    number.clear();
                }
            }
            redraw = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    options.pid = selected.pid;
    log << "Target PID " << selected.pid << " | " << utf8(selected.title) << '\n' << std::flush;
    Job job;
    std::atomic<bool> cancelled{false};
    std::thread worker;
    bool worker_started = false;
    const auto start_worker = [&] {
        worker_started = true;
        worker = std::thread([&] {
            const auto progress = [&](Stage stage, const std::wstring& message) {
                const std::lock_guard lock(job.mutex);
                job.stage = stage;
                job.message = message;
                log << GetTickCount64() << " " << static_cast<int>(stage) << " " << utf8(message) << '\n' << std::flush;
            };
            Result result;
            try {
                result = run(options, cancelled, progress);
            } catch (const std::exception& failure) {
                const std::string text(failure.what());
                result.error.assign(text.begin(), text.end());
                progress(Stage::failed, result.error);
            }
            const std::lock_guard lock(job.mutex);
            job.result = std::move(result);
            job.done = true;
        });
    };
    // Warm the WebUI server during the fake download so it is ready when injection finishes.
    const DWORD warmed_webui = warm_webui(selected.pid);
    bool closing = false;
    int exit = 0;
    std::wstring previous_label;
    bool previously_done = false;
    int previous_percent = -1;
    bool auto_opened = false;
    double shown = 0.0;
    ULONGLONG done_since = 0;
    ULONGLONG last_tick = GetTickCount64();
    while (!closing) {
        const bool resized = screen.update();
        bool done;
        Result result;
        Stage stage;
        {
            const std::lock_guard lock(job.mutex);
            done = job.done;
            result = job.result;
            stage = job.stage;
        }
        // Fake download phase: the bar fills smoothly at ~25% per second (~4 s total).
        // The real injection starts only once the download bar has reached 100%.
        const ULONGLONG now = GetTickCount64();
        const double elapsed = static_cast<double>(now - last_tick) / 1000.0;
        last_tick = now;
        const bool failed = stage == Stage::failed;
        if (!failed && elapsed > 0.0 && elapsed < 1.0 && shown < 100.0) {
            shown = std::min(100.0, shown + 25.0 * elapsed);
        }
        const int percent = static_cast<int>(shown + 1e-6);
        if (percent >= 100 && !worker_started && !closing) {
            start_worker();
        }
        const bool client_ready = done && result.ready && percent >= 100;
        const std::wstring label = failed ? L"Failed"
                                : client_ready ? L"Finished"
                                : (worker_started ? L"Injecting..." : L"Download client...");
        if (resized || label != previous_label || done != previously_done || percent != previous_percent) {
            frame(screen, label, percent, {},
                  failed, done && result.ready);
            previous_label = label;
            previously_done = done;
            previous_percent = percent;
        }
        if (client_ready && done_since == 0) done_since = now;
        if (client_ready && !auto_opened) {
            auto_opened = true;
            std::wstring launch_error;
            if (!open_controls(selected.pid, launch_error)) {
                log << utf8(launch_error) << '\n' << std::flush;
            }
        }
        // On success the injector closes itself five seconds after showing Finished.
        if (done_since != 0 && GetTickCount64() - done_since >= 5000) {
            closing = true;
            cancelled = true;
            exit = 0;
        }
        for (const auto& key : screen.keys()) {
            if (key.wVirtualKeyCode == 'L') open_log();
            if (key.wVirtualKeyCode == 'W' && client_ready) {
                std::wstring launch_error;
                if (!open_controls(selected.pid, launch_error)) {
                    const std::lock_guard lock(job.mutex);
                    job.message = launch_error;
                    log << utf8(launch_error) << '\n' << std::flush;
                }
            }
            if (key.wVirtualKeyCode == 'Q' || key.wVirtualKeyCode == VK_ESCAPE ||
                (done && key.wVirtualKeyCode == VK_RETURN)) {
                closing = true;
                cancelled = true;
                exit = done && !result.error.empty() ? 1 : 0;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    if (worker.joinable()) worker.join();
    if (exit != 0 && warmed_webui != 0) {
        if (const HANDLE child = OpenProcess(PROCESS_TERMINATE, FALSE, warmed_webui)) {
            TerminateProcess(child, 1);
            CloseHandle(child);
        }
    }
    return exit;
}

}
