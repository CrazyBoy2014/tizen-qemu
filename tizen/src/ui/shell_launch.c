#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#endif

#include "tizen/src/emul_state.h"
#include "ecp_launch.h"
#include "shell_launch.h"

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);


static void get_sdb_path(char* buffer, size_t buffer_size) {
    const char* app_dir = get_application_dir_path();
#ifdef CONFIG_WIN32
    snprintf(buffer, buffer_size, "%s\\..\\..\\..\\..\\..\\tools\\sdb.exe", app_dir);
#else
    snprintf(buffer, buffer_size, "%s/../../../../../tools/sdb", app_dir);
#endif
}

#ifdef CONFIG_WIN32
static void get_ansicon_path(char* buffer, size_t buffer_size) {
    const char* app_dir = get_application_dir_path();
    snprintf(buffer, buffer_size, "%s\\..\\..\\..\\..\\..\\tools\\ansicon.exe", app_dir);
}
#endif

// Function to get the serial name
static void get_serial_name(char* buffer, size_t buffer_size) {
    int sdbPort = get_vm_device_serial_number();
    if (is_netclient_tap_attached()) {
        const char* ip = get_guest_ip();
        snprintf(buffer, buffer_size, "%s", ip);
    } else {
        snprintf(buffer, buffer_size, "emulator-%d", sdbPort);
    }
}

#ifdef CONFIG_WIN32
static int launch_shell_win32(const char* command) {
    STARTUPINFOW startupInfo = {0};
    PROCESS_INFORMATION processInfo = {0};

    startupInfo.cb = sizeof(STARTUPINFO);
    startupInfo.dwFlags = STARTF_USESHOWWINDOW;
    startupInfo.wShowWindow = SW_SHOW;

    // Convert command to wide string
    int wlen = MultiByteToWideChar(CP_UTF8, 0, command, -1, NULL, 0);
    LPWSTR wcommand = malloc(wlen * sizeof(WCHAR));
    if (!wcommand) {
        return -1;
    }
    MultiByteToWideChar(CP_UTF8, 0, command, -1, wcommand, wlen);

    BOOL success = CreateProcessW(
        NULL,
        wcommand,
        NULL,
        NULL,
        FALSE,
        CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_CONSOLE,
        NULL,
        NULL,
        &startupInfo,
        &processInfo);

    free(wcommand);

    if (!success) {
        DWORD error = GetLastError();
        LOG_SEVERE("CreateProcessW failed with error code %lu\n", error);
        return -1;
    }

    // Close handles immediately so the parent process doesn't wait for the child
    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    return 0;
}
#endif

void openShell(const char* title) {
    LOG_TRACE("open the shell\n");
    
    char sdb_path[512];
    char sdb_serial_name[256];
    char command[2048] = {0};
    
    get_sdb_path(sdb_path, sizeof(sdb_path));
    get_serial_name(sdb_serial_name, sizeof(sdb_serial_name));
    
#ifdef CONFIG_WIN32
    char ansicon_path[512];
    get_ansicon_path(ansicon_path, sizeof(ansicon_path));
    snprintf(command, sizeof(command), "%s %s -s %s shell", 
             ansicon_path, "sdb", sdb_serial_name);

    LOG_TRACE("%s %s\n", ansicon_path, command);

    int result = launch_shell_win32(command);
    if (result != 0) {
        LOG_WARNING("Failed to open shell\n");
    }

#elif defined CONFIG_DARWIN
    // For macOS, assuming there's a script file as in the original code
    snprintf(command, sizeof(command), "%s/sdbscript %s %s", 
             get_application_dir_path(), sdb_path, sdb_serial_name);

    LOG_TRACE("Command: %s\n", command);

    // Double-fork to prevent zombie processes:
    // 1st fork: parent waits for intermediate child to exit
    // 2nd fork: grandchild runs the command, reparented to init
    pid_t pid = fork();
    if (pid == 0) {
        // Intermediate child - fork again and exit immediately
        pid_t grandpid = fork();
        if (grandpid == 0) {
            // Grandchild - run the shell command
            execl("/bin/sh", "sh", "-c", command, (char *)NULL);
            // If exec fails
            perror("execl");
            _exit(1);
        } else if (grandpid > 0) {
            // Intermediate child exits immediately so parent can reap
            _exit(0);
        } else {
            _exit(1);
        }
    } else if (pid > 0) {
        // Parent process - wait for intermediate child (exits immediately)
        int status;
        waitpid(pid, &status, 0);
        LOG_TRACE("Shell launched\n");
    } else {
        LOG_WARNING("Failed to fork for shell launch\n");
    }

#else
    // Linux implementation using gnome-terminal
    snprintf(command, sizeof(command), "/usr/bin/gnome-terminal --title=%s -x %s -s %s shell", 
             title, sdb_path, sdb_serial_name);

    LOG_TRACE("Command: %s\n", command);

    // Double-fork to prevent zombie processes
    pid_t pid = fork();
    if (pid == 0) {
        // Intermediate child - fork again and exit immediately
        pid_t grandpid = fork();
        if (grandpid == 0) {
            // Grandchild - run the shell command
            execl("/bin/sh", "sh", "-c", command, (char *)NULL);
            // If exec fails
            perror("execl");
            _exit(1);
        } else if (grandpid > 0) {
            // Intermediate child exits immediately so parent can reap
            _exit(0);
        } else {
            _exit(1);
        }
    } else if (pid > 0) {
        // Parent process - wait for intermediate child (exits immediately)
        int status;
        waitpid(pid, &status, 0);
        LOG_TRACE("Shell launched\n");
    } else {
        LOG_WARNING("Failed to fork for shell launch\n");
    }
#endif
}