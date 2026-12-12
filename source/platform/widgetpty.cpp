#include <tvision/tv.h>
#include <tvision/internal/widgetpty.h>

#include <algorithm>
#include <cstring>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#elif defined(_TV_UNIX)
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace tvision
{
namespace
{
constexpr size_t maxPtyInput = 16384;

#ifdef _WIN32

class PtyHandle
{
public:
    PtyHandle() = default;
    ~PtyHandle() { close(); }
    PtyHandle(const PtyHandle &) = delete;
    PtyHandle &operator=(const PtyHandle &) = delete;
    void close()
    {
        if (value)
            CloseHandle(value);
        value = nullptr;
    }
    HANDLE value = nullptr;
};

template<class Function>
Function ptyProc(HMODULE module, const char *name)
{
    FARPROC address = GetProcAddress(module, name);
    static_assert(sizeof(Function) == sizeof(address), "Win32 function pointer size");
    Function result;
    std::memcpy(&result, &address, sizeof(result));
    return result;
}

std::wstring quoteWindowsArg(const std::wstring &arg)
{
    std::wstring out(1, L'"');
    size_t backslashes = 0;
    for (wchar_t c : arg)
    {
        if (c == L'\\')
            ++backslashes;
        else
        {
            out.append(backslashes * (c == L'"' ? 2 : 1), L'\\');
            if (c == L'"')
                out += L'\\';
            out += c;
            backslashes = 0;
        }
    }
    out.append(backslashes * 2, L'\\');
    return out + L'"';
}

std::wstring windowsCommandLine(const std::vector<std::string> &args)
{
    std::wstring command;
    for (const auto &arg : args)
    {
        int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, arg.c_str(), -1, nullptr, 0);
        if (!length)
            return {};
        std::wstring wide(size_t(length), L'\0');
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, arg.c_str(), -1, &wide[0], length);
        wide.pop_back();
        if (!command.empty())
            command += L' ';
        command += quoteWindowsArg(wide);
    }
    return command;
}

COORD ptyDimensions(int cols, int rows)
{
    return {short(std::min(std::max(1, cols), 32767)), short(std::min(std::max(1, rows), 32767))};
}

class WindowsWidgetPty : public WidgetPty
{
    using CreateConsole = HRESULT (WINAPI *)(COORD, HANDLE, HANDLE, DWORD, HANDLE *);
    using ResizeConsole = HRESULT (WINAPI *)(HANDLE, COORD);
    using CloseConsole = void (WINAPI *)(HANDLE);
    HANDLE console = nullptr;
    ResizeConsole resizeConsole = nullptr;
    CloseConsole closeConsole = nullptr;
    PtyHandle output, input, process;
    std::mutex inputMutex;
    std::condition_variable inputReady;
    std::string pending;
    bool stopping = false;
    std::thread writer;
    std::chrono::steady_clock::time_point lastActivity = std::chrono::steady_clock::now();

    void writeInput()
    {
        std::string chunk;
        std::unique_lock<std::mutex> lock(inputMutex);
        while (!stopping)
        {
            inputReady.wait(lock, [&] { return stopping || !pending.empty(); });
            if (stopping)
                break;
            chunk.swap(pending);
            lock.unlock();
            DWORD written;
            bool ok = WriteFile(input.value, chunk.data(), DWORD(chunk.size()), &written, nullptr) &&
                      written == chunk.size();
            chunk.clear();
            lock.lock();
            if (!ok)
                stopping = true;
        }
    }

public:
    ~WindowsWidgetPty() override
    {
        {
            std::lock_guard<std::mutex> lock(inputMutex);
            stopping = true;
        }
        inputReady.notify_one();
        // Close the host's read side before closing ConPTY. On older Windows
        // it otherwise waits for the client to drain the final output.
        output.close();
        if (console)
            closeConsole(console);
        if (writer.joinable())
            writer.join();
    }

    bool launch(const std::vector<std::string> &args, int cols, int rows)
    {
        HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
        auto createConsole = ptyProc<CreateConsole>(kernel, "CreatePseudoConsole");
        resizeConsole = ptyProc<ResizeConsole>(kernel, "ResizePseudoConsole");
        closeConsole = ptyProc<CloseConsole>(kernel, "ClosePseudoConsole");
        if (!createConsole || !resizeConsole || !closeConsole)
            return false;
        auto command = windowsCommandLine(args);
        if (command.empty())
            return false;
        PtyHandle consoleInput, consoleOutput;
        if (!CreatePipe(&consoleInput.value, &input.value, nullptr, 0) ||
            !CreatePipe(&output.value, &consoleOutput.value, nullptr, 0) ||
            FAILED(createConsole(ptyDimensions(cols, rows), consoleInput.value, consoleOutput.value, 0, &console)))
            return false;
        consoleInput.close();
        consoleOutput.close();

        SIZE_T size = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
        std::vector<char> storage(size);
        auto *list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
        if (!size || !InitializeProcThreadAttributeList(list, 1, 0, &size))
            return false;
        STARTUPINFOEXW startup {};
        startup.StartupInfo.cb = sizeof(startup);
        // Let the pseudoconsole supply these handles even when the host's
        // standard streams were redirected.
        startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        startup.lpAttributeList = list;
        PROCESS_INFORMATION child {};
        constexpr DWORD_PTR pseudoConsoleAttribute = 0x00020016;
        bool created = UpdateProcThreadAttribute(list, 0, pseudoConsoleAttribute,
                                                  console, sizeof(console), nullptr, nullptr) &&
                       CreateProcessW(nullptr, &command[0], nullptr, nullptr, FALSE,
                                      EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr,
                                      &startup.StartupInfo, &child);
        DeleteProcThreadAttributeList(list);
        if (!created)
            return false;
        CloseHandle(child.hThread);
        process.value = child.hProcess;
        writer = std::thread(&WindowsWidgetPty::writeInput, this);
        return true;
    }

    int readOutput(char *buffer, int capacity) override
    {
        DWORD available, read;
        if (!PeekNamedPipe(output.value, nullptr, 0, nullptr, &available, nullptr))
            return -1;
        if (!available)
        {
            auto now = std::chrono::steady_clock::now();
            if (WaitForSingleObject(process.value, 0) != WAIT_OBJECT_0)
                lastActivity = now;
            // ConPTY can emit a final frame after the client process exits.
            return now - lastActivity >= std::chrono::milliseconds(100) ? -1 : 0;
        }
        if (!ReadFile(output.value, buffer, std::min(DWORD(capacity), available), &read, nullptr))
            return -1;
        lastActivity = std::chrono::steady_clock::now();
        return int(read);
    }

    bool queueInput(const char *data, size_t size) override
    {
        std::lock_guard<std::mutex> lock(inputMutex);
        if (stopping || size > maxPtyInput - pending.size())
            return false;
        pending.append(data, size);
        inputReady.notify_one();
        return true;
    }

    void resize(int cols, int rows) override
    {
        resizeConsole(console, ptyDimensions(cols, rows));
    }
};

#elif defined(_TV_UNIX)

class UnixWidgetPty : public WidgetPty
{
    int master = -1;
    pid_t child = -1;
    std::string pending;

    bool flushInput()
    {
        if (pending.empty())
            return true;
        ssize_t count = write(master, pending.data(), pending.size());
        if (count > 0)
            pending.erase(0, size_t(count));
        return count >= 0 || errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
    }

public:
    ~UnixWidgetPty() override
    {
        if (master >= 0)
            close(master);
        if (child > 0 && waitpid(child, nullptr, WNOHANG) == 0)
        {
            kill(-child, SIGHUP);
            kill(child, SIGKILL);
            while (waitpid(child, nullptr, 0) < 0 && errno == EINTR)
                ;
        }
    }

    bool launch(const std::vector<std::string> &args, int cols, int rows)
    {
        master = posix_openpt(O_RDWR | O_NOCTTY);
        if (master < 0 || fcntl(master, F_SETFD, FD_CLOEXEC) == -1 ||
            grantpt(master) == -1 || unlockpt(master) == -1)
            return false;
        const char *name = ptsname(master);
        if (!name)
            return false;
        auto slave = std::string(name);
        std::vector<char *> argv;
        for (const auto &arg : args)
            argv.push_back(const_cast<char *>(arg.c_str()));
        argv.push_back(nullptr);
        if (fcntl(master, F_SETFL, O_NONBLOCK) == -1)
            return false;
        resize(cols, rows);
        int slaveFd = open(slave.c_str(), O_RDWR | O_NOCTTY);
        if (slaveFd < 0)
            return false;
        if (fcntl(slaveFd, F_SETFD, FD_CLOEXEC) == -1)
        {
            close(slaveFd);
            return false;
        }
        child = fork();
        if (child == 0)
        {
            close(master);
            if (setsid() != -1 && ioctl(slaveFd, TIOCSCTTY, 0) != -1 &&
                dup2(slaveFd, STDIN_FILENO) != -1 && dup2(slaveFd, STDOUT_FILENO) != -1 &&
                dup2(slaveFd, STDERR_FILENO) != -1)
            {
                if (slaveFd > STDERR_FILENO)
                    close(slaveFd);
                execvp(argv[0], argv.data());
            }
            _exit(127);
        }
        close(slaveFd);
        return child > 0;
    }

    int readOutput(char *buffer, int capacity) override
    {
        if (!flushInput())
            pending.clear();
        ssize_t readCount = read(master, buffer, capacity);
        if (readCount > 0)
            return int(readCount);
        if (readCount < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
            return 0;
        return -1;
    }

    bool queueInput(const char *data, size_t size) override
    {
        if (size > maxPtyInput - pending.size())
            return false;
        pending.append(data, size);
        return flushInput();
    }

    void resize(int cols, int rows) override
    {
        struct winsize dims {};
        dims.ws_col = static_cast<unsigned short>(std::min(std::max(1, cols), 65535));
        dims.ws_row = static_cast<unsigned short>(std::min(std::max(1, rows), 65535));
        ioctl(master, TIOCSWINSZ, &dims);
    }
};

#endif
}

std::unique_ptr<WidgetPty> WidgetPty::start(const std::vector<std::string> &args, int cols, int rows)
{
    if (args.empty() || args[0].empty())
        return nullptr;
    for (const auto &arg : args)
        if (arg.find('\0') != std::string::npos)
            return nullptr;
#if defined(_WIN32) || defined(_TV_UNIX)
#ifdef _WIN32
    auto process = std::make_unique<WindowsWidgetPty>();
#else
    auto process = std::make_unique<UnixWidgetPty>();
#endif
    if (process->launch(args, cols, rows))
        return process;
#else
    (void) cols;
    (void) rows;
#endif
    return nullptr;
}
}
