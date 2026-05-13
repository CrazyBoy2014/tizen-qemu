#ifndef ECP_LAUNCH_H
#define ECP_LAUNCH_H

#define MSG_INVALID_JAVA_PATH "Failed to get java path."
#define MSG_ECP_NOT_EXIST "Control Panel binary file does not exist.\n"
#define SDK_ROOT_PATH "../../../../../"
#define SDK_EMULATOR_TOOLS_BIN_PATH  SDK_ROOT_PATH"tools/emulator/bin/"
#define SDK_EMULATOR_BIN_PATH "../../../common/emulator_v2/bin/"
#define SDK_EMULATOR_IMAGES_PATH "../images/"
#define SDK_EMULATOR_ICONS_PATH "../icons/"

#define SDK_ECP_FILE "emulator-control-panel"
#define SDK_ECP_FILE_JAR "emulator-control-panel.jar"
#define MSG_INVALID_ECP_OPEN "Error launching ECP: "

// Helper function declarations
int split_proxy_address(const char* proxy_addr, char** host, char** port);
void add_proxy_arguments(char*** arguments, int* arg_count, int* arg_capacity);
char* build_logging_command(const char* command, char** arguments, int arg_count);
char* get_working_directory(const char* command);
int launchControlPanel(const char* command, char** additional_args, int additional_arg_count);
int file_exists(const char* path);
char* get_application_dir_path(void);
char* combine_paths(const char* path1, const char* path2);
char* get_absolute_path(const char* path);
void slotControlPanel(void);

#endif
