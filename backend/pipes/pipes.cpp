#include <windows.h>
#include <iostream>
#include <string>

const int BUFFER_SIZE = 512;

static bool readLineFromHandle(HANDLE h, std::string& out) {
    out.clear();
    char ch;
    DWORD n;
    while (true) {
        if (!ReadFile(h, &ch, 1, &n, NULL)) return false;
        if (n == 0) return false;
        if (ch == '\n') break;
        if (ch != '\r') out.push_back(ch);
    }
    return true;
}

static bool writeLineToHandle(HANDLE h, const std::string& s) {
    std::string data = s + "\n";
    const char* p = data.c_str();
    DWORD total = 0;
    DWORD toWrite = static_cast<DWORD>(data.size());
    while (total < toWrite) {
        DWORD written = 0;
        if (!WriteFile(h, p + total, toWrite - total, &written, NULL)) return false;
        total += written;
    }
    return true;
}

int childMain() {
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "exit") {
            std::cout << "Conexao encerrada\n";
            std::cout.flush();
            break;
        }
        std::cout << "Mensagem recebida com sucesso! Pode mandar mais.\n";
        std::cout.flush();
    }
    return 0;
}

int parentMain() {
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;

    HANDLE childStdOutRead = NULL, childStdOutWrite = NULL;
    if (!CreatePipe(&childStdOutRead, &childStdOutWrite, &sa, 0)) return 1;
    SetHandleInformation(childStdOutRead, HANDLE_FLAG_INHERIT, 0);

    HANDLE childStdInRead = NULL, childStdInWrite = NULL;
    if (!CreatePipe(&childStdInRead, &childStdInWrite, &sa, 0)) return 1;
    SetHandleInformation(childStdInWrite, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.hStdError = childStdOutWrite;
    si.hStdOutput = childStdOutWrite;
    si.hStdInput = childStdInRead;
    si.dwFlags |= STARTF_USESTDHANDLES;

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));

    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    std::string cmd = std::string("\"") + exePath + "\" --child";

    if (!CreateProcessA(NULL, cmd.data(), NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return 1;

    CloseHandle(childStdOutWrite);
    CloseHandle(childStdInRead);

    std::string message;
    while (true) {
        std::cout << "Digite sua mensagem (ou 'exit' para sair): ";
        if (!std::getline(std::cin, message)) break;
        if (!writeLineToHandle(childStdInWrite, message)) break;
        std::string response;
        if (!readLineFromHandle(childStdOutRead, response)) break;
        std::cout << "Resposta do processo filho: " << response << std::endl;
        if (message == "exit") break;
    }

    CloseHandle(childStdInWrite);
    std::string drain;
    while (readLineFromHandle(childStdOutRead, drain)) {}
    CloseHandle(childStdOutRead);

    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--child") return childMain();
    return parentMain();
}
