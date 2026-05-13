#include "tizen/src/util/osutil.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#include <process.h>
#define access _access
#define F_OK 0
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <libgen.h>
#include <dirent.h>
#endif

#include "ecp_launch.h"
#include "tizen/src/emul_state.h"

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);

#ifdef _WIN32
char *win_dirname(char *path);
#endif

// Helper function to get proxy parts
int split_proxy_address(const char *proxy_addr, char **host, char **port)
{
    char *colon = strchr(proxy_addr, ':');
    if (!colon)
    {
        return -1;
    }

    int host_len = colon - proxy_addr;
    *host = malloc(host_len + 1);
    if (!*host)
    {
        return -1;
    }
    strncpy(*host, proxy_addr, host_len);
    (*host)[host_len] = '\0';

    *port = strdup(colon + 1);
    if (!*port)
    {
        free(*host);
        return -1;
    }

    return 0;
}

// Helper function to add proxy arguments
void add_proxy_arguments(char ***arguments, int *arg_count, int *arg_capacity)
{
    const char *https_proxy_addr = get_https_proxy_addr();
    if (!https_proxy_addr)
    {
        return;
    }

    char *host = NULL;
    char *port = NULL;

    if (split_proxy_address(https_proxy_addr, &host, &port) < 0)
    {
        return;
    }

    // Resize arguments array if needed
    if (*arg_count + 2 >= *arg_capacity)
    {
        *arg_capacity *= 2;
        *arguments = realloc(*arguments, *arg_capacity * sizeof(char *));
        if (!*arguments)
        {
            free(host);
            free(port);
            return;
        }
    }

    // Add proxy arguments
    char *httpsProxyAddr = malloc(strlen("-Dhttps.proxyHost=") + strlen(host) + 1);
    char *httpsProxyPort = malloc(strlen("-Dhttps.proxyPort=") + strlen(port) + 1);

    if (httpsProxyAddr && httpsProxyPort)
    {
        sprintf(httpsProxyAddr, "-Dhttps.proxyHost=%s", host);
        sprintf(httpsProxyPort, "-Dhttps.proxyPort=%s", port);

        (*arguments)[*arg_count] = httpsProxyAddr;
        (*arguments)[*arg_count + 1] = httpsProxyPort;
        *arg_count += 2;
    }
    else
    {
        free(httpsProxyAddr);
        free(httpsProxyPort);
    }

    free(host);
    free(port);
}

// Helper function to build logging command string
char *build_logging_command(const char *command, char **arguments, int arg_count)
{
    // Calculate required buffer size
    size_t len = strlen("launching ecp: \"") + strlen(command) + 3; // 3 for quotes and null terminator

    for (int i = 0; i < arg_count; i++)
    {
        len += strlen(arguments[i]) + 3; // 3 for quotes and space
    }

    char *logging_command = malloc(len);
    if (!logging_command)
    {
        return NULL;
    }

    // Build the string
    sprintf(logging_command, "launching ecp: \"%s\"", command);

    for (int i = 0; i < arg_count; i++)
    {
        strcat(logging_command, " \"");
        strcat(logging_command, arguments[i]);
        strcat(logging_command, "\"");
    }

    return logging_command;
}

// Helper function to get working directory
#ifdef _WIN32
char *win_dirname(char *path)
{
    // Find the last backslash or forward slash
    char *last_sep = strrchr(path, '\\');
    if (!last_sep) {
        last_sep = strrchr(path, '/');
    }
    
    if (last_sep) {
        // Null terminate at the last separator to get directory
        *last_sep = '\0';
        return path;
    } else {
        // No separator found, return current directory
        return strdup(".");
    }
}
#endif

char *get_working_directory(const char *command)
{
    char *command_copy = strdup(command);
    if (!command_copy)
    {
        return NULL;
    }

#ifdef _WIN32
    char *dir = win_dirname(command_copy);
    char *result = strdup(dir);
    if(!strcmp(dir, ".")) {
        free(dir); // Free the memory allocated by win_dirname when it returns "."
    }
#else
    char *dir = dirname(command_copy);
    char *result = strdup(dir);
#endif

    free(command_copy);
    return result;
}

// Main function to launch control panel
int launchControlPanel(const char *command, char **additional_args, int additional_arg_count)
{
    // Initial arguments array setup
    LOG_TRACE("[ecp_launch] Launching Control Panel with command : %s\n", command);
    int arg_capacity = additional_arg_count + 10; // Extra space for proxy args
    int arg_count = 0;
    char **arguments = g_malloc(arg_capacity * sizeof(char *));

    if (!arguments)
    {
        return -1;
    }

    // Copy additional arguments
    for (int i = 0; i < additional_arg_count; i++)
    {
        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
            if (!arguments)
            {
                return -1;
            }
        }
        arguments[arg_count++] = strdup(additional_args[i]);
    }

    // Add proxy arguments if needed
    add_proxy_arguments(&arguments, &arg_count, &arg_capacity);

    // Build logging command
    char *logging_command = build_logging_command(command, arguments, arg_count);
    if (logging_command)
    {
        LOG_INFO("INFO: %s\n", logging_command); // Equivalent to qInfo()
        free(logging_command);
    }

    // Get working directory
    char *working_dir = get_working_directory(command);

#ifdef _WIN32
    // Windows implementation
    // Build command line
    size_t cmd_line_len = strlen(command) + 3; // 2 quotes + null terminator
    for (int i = 0; i < arg_count; i++)
    {
        cmd_line_len += strlen(arguments[i]) + 3; // 2 quotes + space
    }

    char *cmd_line = malloc(cmd_line_len);
    if (!cmd_line)
    {
        // Cleanup
        for (int i = 0; i < arg_count; i++)
        {
            free(arguments[i]);
        }
        free(arguments);
        free(working_dir);
        return -1;
    }

    sprintf(cmd_line, "\"%s\"", command);
    for (int i = 0; i < arg_count; i++)
    {
        strcat(cmd_line, " \"");
        strcat(cmd_line, arguments[i]);
        strcat(cmd_line, "\"");
    }

    // Convert to wide string
    int wlen = MultiByteToWideChar(CP_UTF8, 0, cmd_line, -1, NULL, 0);
    LPWSTR wcmd_line = malloc(wlen * sizeof(WCHAR));
    if (!wcmd_line)
    {
        free(cmd_line);
        // Cleanup
        for (int i = 0; i < arg_count; i++)
        {
            free(arguments[i]);
        }
        free(arguments);
        free(working_dir);
        return -1;
    }
    MultiByteToWideChar(CP_UTF8, 0, cmd_line, -1, wcmd_line, wlen);

    // Convert working directory to wide string
    LPWSTR wworking_dir = NULL;
    if (working_dir && strlen(working_dir) > 0)
    {
        int wdir_len = MultiByteToWideChar(CP_UTF8, 0, working_dir, -1, NULL, 0);
        wworking_dir = malloc(wdir_len * sizeof(WCHAR));
        if (wworking_dir)
        {
            MultiByteToWideChar(CP_UTF8, 0, working_dir, -1, wworking_dir, wdir_len);
        }
    }

    STARTUPINFOW startupInfo = {0};
    startupInfo.cb = sizeof(STARTUPINFO);
    startupInfo.dwFlags = STARTF_USESHOWWINDOW;
    startupInfo.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION processInfo = {0};

    BOOL success = CreateProcessW(
        NULL,
        wcmd_line,
        NULL,
        NULL,
        FALSE,
        CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_CONSOLE,
        NULL,
        wworking_dir,
        &startupInfo,
        &processInfo);

    if (!success)
    {
        DWORD error = GetLastError();
        char error_msg[256];
        sprintf(error_msg, "%s%lu", MSG_INVALID_ECP_OPEN, error);
        // showMsgBox(1, error_msg); // Assuming 1 is warning type

        free(wcmd_line);
        free(wworking_dir);
        free(cmd_line);
        // Cleanup
        for (int i = 0; i < arg_count; i++)
        {
            free(arguments[i]);
        }
        free(arguments);
        free(working_dir);
        return -1;
    }

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    free(wcmd_line);
    free(wworking_dir);
    free(cmd_line);

#else
    // Unix/Linux implementation
    pid_t pid = fork();

    if (pid == 0)
    {
        // Child process
        if (working_dir && strlen(working_dir) > 0)
        {
            if (chdir(working_dir) != 0)
            {
                // Failed to change directory, but continue anyway
                perror("chdir");
            }
        }

        // Build argument array for exec
        char **exec_args = malloc((arg_count + 2) * sizeof(char *));
        if (!exec_args)
        {
            exit(1);
        }

        exec_args[0] = (char *)command;
        for (int i = 0; i < arg_count; i++)
        {
            exec_args[i + 1] = arguments[i];
        }
        exec_args[arg_count + 1] = NULL;

        // Execute the command
        execvp(command, exec_args);

        // If we reach here, exec failed
        perror("execvp");
        exit(1);
    }
    else if (pid > 0)
    {
        // Parent process - briefly check if child started successfully
        int status;
        // Wait for a short time (100ms) to see if child exits immediately
        sleep(0.1);

        // Non-blocking check if child has already exited
        pid_t result = waitpid(pid, &status, WNOHANG);
        if (result == 0)
        {
            // Child is still running, which is good
            LOG_TRACE("Launched Control Panel with PID %d\n", pid);
        }
        else if (result > 0)
        {
            // Child exited immediately, something went wrong
            LOG_INFO("Control Panel exited immediately with status %d\n", status);
        }
        // If result < 0, waitpid failed, but we continue anyway
    }
    else
    {
        // Fork failed
        char error_msg[256];
        sprintf(error_msg, "%s%s", MSG_INVALID_ECP_OPEN, strerror(errno));
        // showMsgBox(1, error_msg); // Assuming 1 is warning type

        // Cleanup
        for (int i = 0; i < arg_count; i++)
        {
            free(arguments[i]);
        }
        free(arguments);
        free(working_dir);
        return -1;
    }
#endif

    // Cleanup
    for (int i = 0; i < arg_count; i++)
    {
        free(arguments[i]);
    }
    free(arguments);
    free(working_dir);

    return 0;
}

// Helper function to check if file exists
int file_exists(const char *path)
{
    return access(path, F_OK) == 0;
}

// Helper function to get application directory path
char *get_application_dir_path(void)
{
#ifdef _WIN32
    char *path = malloc(MAX_PATH);
    if (GetModuleFileName(NULL, path, MAX_PATH) != 0)
    {
        char *last_sep = strrchr(path, '\\');
        if (last_sep)
        {
            *last_sep = '\0';
        }
    }
    return path;
#else
    char *path = malloc(1024);
    ssize_t len = readlink("/proc/self/exe", path, 1023);
    if (len != -1)
    {
        path[len] = '\0';
        char *last_sep = strrchr(path, '/');
        if (last_sep)
        {
            *last_sep = '\0';
        }
    }
    return path;
#endif
}

// Helper function to combine paths
char *combine_paths(const char *path1, const char *path2)
{
    size_t len1 = strlen(path1);
    size_t len2 = strlen(path2);
    char *result = malloc(len1 + len2 + 2); // +2 for separator and null terminator

    strcpy(result, path1);

#ifdef _WIN32
    if (result[len1 - 1] != '\\')
    {
        strcat(result, "\\");
    }
#else
    if (result[len1 - 1] != '/')
    {
        strcat(result, "/");
    }
#endif
    strcat(result, path2);

    return result;
}

// Helper function to get absolute path
char *get_absolute_path(const char *path)
{
#ifdef _WIN32
    char *abs_path = malloc(MAX_PATH);
    if (_fullpath(abs_path, path, MAX_PATH) == NULL)
    {
        free(abs_path);
        return NULL;
    }
    return abs_path;
#else
    char *abs_path = realpath(path, NULL);
    if (abs_path == NULL)
    {
        LOG_WARNING("failed to get abs_path\n");
        return NULL;
    }
    return abs_path;
#endif
}

static void add_argument(char **arguments, int *arg_count, int *arg_capacity, char *arg)
{
    if (*arg_count >= *arg_capacity)
    {
        *arg_capacity *= 2;
        char **temp = realloc(arguments, *arg_capacity * sizeof(char *));
        if (!temp)
        {
            LOG_SEVERE("Failed to increase memory with argument %s\n", arg);
            return;
        }
        arguments = temp;
    }
    arguments[*arg_count] = arg;
    *arg_count = *arg_count + 1;
}

// Function to handle slotControlPanel
void slotControlPanel(void)
{
    LOG_TRACE("Control Panel\n");

    char *command = NULL;
    char **arguments = NULL;
    int arg_count = 0;
    int arg_capacity = 10;

    arguments = g_malloc(arg_capacity * sizeof(char *));
    if (!arguments)
    {
        return;
    }
    LOG_TRACE("%d size of capacity reserved for arg_capacity\n", arg_capacity);

    // Check for new ECP
    char *app_dir = get_application_dir_path();
    char *ecp_path = NULL;
    char *ecp_command = NULL;

#ifdef _WIN32
    char *tmp_path = combine_paths(app_dir, SDK_EMULATOR_TOOLS_BIN_PATH);
    char *ecp_filename = g_malloc(strlen(SDK_ECP_FILE) + strlen(".cmd") + 1);
    sprintf(ecp_filename, "%s%s", SDK_ECP_FILE, ".cmd");
    ecp_path = combine_paths(tmp_path, ecp_filename);
    free(tmp_path);
    free(ecp_filename);
#elif defined(__APPLE__)
    char *tmp_path = combine_paths(app_dir, SDK_EMULATOR_TOOLS_BIN_PATH);
    char *ecp_filename = g_malloc(strlen(SDK_ECP_FILE) + strlen(".app") + 1);
    sprintf(ecp_filename, "%s%s", SDK_ECP_FILE, ".app");
    ecp_path = combine_paths(tmp_path, ecp_filename);
    free(tmp_path);
    free(ecp_filename);
#else
    char *tmp_path = combine_paths(app_dir, SDK_EMULATOR_TOOLS_BIN_PATH);
    LOG_TRACE("tmp path %s\n", tmp_path);
    ecp_path = combine_paths(tmp_path, SDK_ECP_FILE);
    LOG_TRACE("ecp path %s\n", ecp_path);
    free(tmp_path);
#endif

    ecp_command = get_absolute_path(ecp_path);
    LOG_TRACE("ecp command : %s\n", ecp_command);
    if (file_exists(ecp_command))
    {
#ifdef __APPLE__
        // In macOS, launch .app using "open" command
        // ex : open -n  emulator-control-panel.app --args vm_name=... platform_version=...
        command = strdup("open");
        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = strdup("-n");
        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = strdup(ecp_command);
        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = strdup("--args");
#else
        command = strdup(ecp_command);
#endif

        // Get UI info
        const char *vm_name = get_vm_name();
        const char *platform_version = get_platform_version();
        const char *profile_name = get_profile_name();
        int base_port = get_vm_base_port();
        LOG_TRACE("Retreiving argument option value done\n");
        LOG_INFO("vm name : %s\n", vm_name);
        LOG_INFO("platform version : %s\n", platform_version);
        LOG_INFO("profile name : %s\n", profile_name);
        LOG_INFO("base port : %d\n", base_port);

        // Create arguments
        char *vm_name_opt = g_malloc(strlen("vm_name=") + strlen(vm_name) + 1);
        char *platform_version_opt = g_malloc(strlen("platform_version=") + strlen(platform_version) + 1);
        char *profile_opt = g_malloc(strlen("profile=") + strlen(profile_name) + 1);
        char *base_port_opt = g_malloc(strlen("base_port=") + 12); // Enough for int
        LOG_TRACE("Preparing memory allocation for argument opt\n");

        sprintf(vm_name_opt, "vm_name=%s", vm_name);
        sprintf(platform_version_opt, "platform_version=%s", platform_version);
        sprintf(profile_opt, "profile=%s", profile_name);
        sprintf(base_port_opt, "base_port=%d", base_port);

        LOG_TRACE("Preparing arguments done\n");
        // Add arguments
        add_argument(arguments, &arg_count, &arg_capacity, vm_name_opt);
        add_argument(arguments, &arg_count, &arg_capacity, platform_version_opt);
        add_argument(arguments, &arg_count, &arg_capacity, profile_opt);
        add_argument(arguments, &arg_count, &arg_capacity, base_port_opt);

        LOG_TRACE("Adding argument done\n");

        // Launch control panel
        launchControlPanel(command, arguments, arg_count);

        // Cleanup
        free(command);
        free(ecp_path);
        free(ecp_command);
        free(app_dir);
        // free(vm_name);

        for (int i = 0; i < arg_count; i++)
        {
            free(arguments[i]);
        }
        free(arguments);

        return;
    }

    // Check for old ECP
    char *old_jar_path = combine_paths(app_dir, SDK_EMULATOR_BIN_PATH);
    char *old_jar = combine_paths(old_jar_path, SDK_ECP_FILE_JAR);
    char *old_jar_abs = get_absolute_path(old_jar);

    if (file_exists(old_jar_abs))
    {
        // Find java path
        const char *java_path;
        get_java_path(&java_path);

        if (java_path)
        {
            command = strdup(java_path);
        }
        else
        {
            // Can not enter here...
            // showMsgBox(1, MSG_INVALID_JAVA_PATH); // Assuming 1 is warning type

            // Cleanup
            free(ecp_path);
            free(ecp_command);
            free(app_dir);
            free(old_jar_path);
            free(old_jar);
            free(old_jar_abs);

            for (int i = 0; i < arg_count; i++)
            {
                free(arguments[i]);
            }
            free(arguments);

            return;
        }

#if defined(__x86_64__) || defined(_WIN64)
        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = strdup("-d64");
#endif

#ifdef __APPLE__
        /* SWT Display must be created on main thread due to Cocoa restrictions */
        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = strdup("-XstartOnFirstThread");
#endif

        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = strdup("-jar");

        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = strdup(old_jar_abs);

        const char *vm_name = get_vm_name();
        const char *profile_name = get_profile_name();
        int base_port = get_vm_base_port();

        // Create arguments
        char *vm_name_opt = malloc(strlen("vmname=") + strlen(vm_name) + 1);
        char *profile_opt = malloc(strlen("profile=") + strlen(profile_name) + 1);
        char *base_port_opt = malloc(strlen("base.port=") + 12); // Enough for int

        sprintf(vm_name_opt, "vmname=%s", vm_name);
        sprintf(profile_opt, "profile=%s", profile_name);
        sprintf(base_port_opt, "base.port=%d", base_port);

        // Add arguments
        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = vm_name_opt;

        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = profile_opt;

        if (arg_count >= arg_capacity)
        {
            arg_capacity *= 2;
            arguments = realloc(arguments, arg_capacity * sizeof(char *));
        }
        arguments[arg_count++] = base_port_opt;

        // Launch control panel
        launchControlPanel(command, arguments, arg_count);

        // Cleanup
        free(command);
        free(ecp_path);
        free(ecp_command);
        free(app_dir);
        free(old_jar_path);
        free(old_jar);
        free(old_jar_abs);
        // free(vm_name);

        for (int i = 0; i < arg_count; i++)
        {
            free(arguments[i]);
        }
        free(arguments);

        return;
    }

    // We can not launch ControlPanel
    // showMsgBox(1, MSG_ECP_NOT_EXIST); // Assuming 1 is warning type

    // Cleanup
    free(ecp_path);
    free(ecp_command);
    free(app_dir);
    free(old_jar_path);
    free(old_jar);
    free(old_jar_abs);

    for (int i = 0; i < arg_count; i++)
    {
        free(arguments[i]);
    }
    free(arguments);

    return;
}