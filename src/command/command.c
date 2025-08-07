#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "mylog.h"
#include "command.h"

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_KEY_STRING      512

// -- Static functions
static FileHandler_t s_MyFile;
static FileHandler_t *pFile = &s_MyFile;
static int command__clear(int argc, char **argv);

// -- Static variables
static const 
CommandEntry_t s_CommandTable[] = {
    { "help"        ,   command_help        ,   0 },
    { "add"         ,   command_add         ,   2 },
    { "list"        ,   command_list        ,   0 },
    { "printenv"    ,   command_printenv    ,   1 },
    { "print"       ,   command_printenv    ,   1 },
    { "del"         ,   command_delete      ,   1 },
    { "edit"        ,   command_edit        ,   2 },


    // helper
    { "clear"   ,  command__clear    ,   0 },
};

const CommandEntry_t *p_CommandTable = s_CommandTable;

// -------- Private functions -------- //
static int command__save_key(const char *key)
{
    FILE *fp = fopen(DOTFILE_NAME, "a");
    if (!fp) {
        perror("Error opening dotfile");
        return 1;
    }

    fprintf(fp, "%s\n", key);
    fclose(fp);

    printf("Saved: %s\n", key);
    return 0;
}

static int command__remove_key(const char *key)
{
    FILE *fp = fopen(DOTFILE_NAME, "r");
    if (!fp) {
        perror("Error opening dotfile");
        return 1;
    }

    FILE *tmp_fp = fopen(".temp_env", "w");
    if (!tmp_fp) {
        perror("Error open temp file");
        fclose(fp);
        return 1;
    }

    char line[MAX_KEY_STRING];
    size_t key_len = strlen(key);

    while (fgets(line, sizeof(line), fp)) {
        printf("%s\n", line);
        // Skip lines that start with the key_to_delete followed by '='
        if (strncmp(line, key, key_len) == 0) {
            continue;  // skip this line
        }
        fputs(line, tmp_fp);
    }

    fclose(fp);
    fclose(tmp_fp);

    // Replace original file with the temp file
    if (remove(DOTFILE_NAME) != 0) {
        perror("Failed to remove original file");
        return -1;
    }

    if (rename(".temp_env", DOTFILE_NAME) != 0) {
        perror("Failed to rename temp file");
        return -1;
    }

    return 0;
}

static int command__add_user_envvar(const char *key, const char *value)
{
    // Construct command
    char command[MAX_KEY_STRING];
    snprintf(command, sizeof(command), "setx %s %s", key, value);

    int result = system(command);
    if (result != 0) {
        printf("Fail to set env var: %s\n", key);
        return 1;
    } else {
        printf("Set user environment success\n");
    }

    return 0;
}


static int command__get_user_envvar(const char *key)
{
#ifdef _WIN32
    HKEY hKey;
    DWORD type = 0;
    char value[1024];
    DWORD valueLen = sizeof(value);

    // Open user environment key
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Environment", 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        fprintf(stderr, "Failed to open registry key.\n");
        return 1;
    }

    // Query the value
    LONG result = RegQueryValueExA(hKey, key, NULL, &type, (LPBYTE)value, &valueLen);
    RegCloseKey(hKey);

    if (result == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) {
        value[valueLen] = '\0';  // Null-terminate, just in case
        printf("%-8s = %s\n", key, value);
        return 0;
    } else {
        printf("Environment variable '%s' not found in registry.\n", key);
        return 1;
    }
#else
    printf("This isn't Window @@\n");
    return 1;
#endif
}


static int command__clear(int argc, char **argv)
{
    #ifdef _WIN32
    return system("cls");
    #else
    return system("clear");
    #endif
}

static int command__delete_user_envvar(const char *key)
{
#ifdef _WIN32
    if (!key || key[0] == '\0') {
        fprintf(stderr, "Invalid environment variable name.\n");
        return 1;
    }

    if (command__get_user_envvar(key) != 0) {
        return 1;
    }

    HKEY hKey;
    LONG result;

    // Open the key with write access
    result = RegOpenKeyExA(HKEY_CURRENT_USER, "Environment", 0, KEY_SET_VALUE, &hKey);
    if (result != ERROR_SUCCESS) {
        fprintf(stderr, "Failed to open registry key (error %ld)\n", result);
        return 2;
    }

    // Delete the value
    result = RegDeleteValueA(hKey, key);
    RegCloseKey(hKey);

    if (result == ERROR_FILE_NOT_FOUND) {
        fprintf(stderr, "Variable '%s' not found in user environment.\n", key);
        return 3;
    } else if (result != ERROR_SUCCESS) {
        fprintf(stderr, "Failed to delete variable '%s' (error %ld)\n", key, result);
        return 4;
    }

    printf("Environment variable '%s' deleted successfully.\n", key);

    //broadcast the change so other apps are notified
    SendMessageTimeoutA(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        (LPARAM)"Environment", SMTO_ABORTIFHUNG, 5000, NULL);
    return 0;
#else
    printf("This isn't Window @@\n");
    return 1;
#endif
}

static int command__edit_user_envvar(const char *key, const char *newValue)
{
#ifdef _WIN32
    if (!key || key[0] == '\0') {
        fprintf(stderr, "Invalid environment variable name.\n");
        return 1;
    }

    if (command__get_user_envvar(key) != 0) {
        return 1;
    }

    HKEY hKey;
    LONG result;

    // Open the registry key where setx stores user variables
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Environment", 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS) {
        printf("Failed to open registry key.\n");
        return 1;
    }

    // Set the new value
    if (RegSetValueExA(hKey, key, 0, REG_SZ, (const BYTE*)newValue, strlen(newValue) + 1) != ERROR_SUCCESS) {
        printf("Failed to set registry value.\n");
        RegCloseKey(hKey);
        return 1;
    }

    RegCloseKey(hKey);

    // Notify the system that environment variables changed
    SendMessageTimeoutA(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)"Environment",
                        SMTO_ABORTIFHUNG, 5000, NULL);

    printf("Successfully updated %s to \"%s\"\n", key, newValue);
    return 0;
#else
    printf("This isn't Window @@\n");
    return 1;
#endif
}

// -------- Public functions -------- //

int command_load_key_list(void)
{
    // reset struct
    memset(pFile, 0, sizeof(FileHandler_t));

    FILE *fp = fopen(DOTFILE_NAME, "r");
    if (!fp) {
        perror("Error opening dotfile");
        return 1;
    }

    char line[MAX_KEY_STRING];
    int index = 0;
    while (fgets(line, sizeof(line), fp)) {
        // skip new line and comment
        if ((strcmp(line, "\n") == 0) || 
            (line[0] == '#')) 
        {
            continue;
        }

        // Remove newline character
        line[strcspn(line, "\n")] = 0;
        // LOG_DEBUG("we get: %s", line);

        pFile->list[index] = strdup(line);
        index++;
    }
    fclose(fp);

    pFile->total = index;
    return 0;
}

int command_get_num_commands(void) {
    return sizeof(s_CommandTable) / sizeof(s_CommandTable[0]);
}


int command_help(int argc, char **argv)
{
    printf("Usage:\n");
    printf("  %s <command> [arguments]\n\n", EXECUTE_FILE_NAME);

    printf("Available commands:\n");
    printf("  help                         Show this help message\n");
    printf("  exit                         Exit the program\n");
    printf("  add <key> <value>            Add a new environment variable\n");
    printf("  list                         List all managed environment variable keys\n\n");
    
    printf("  printenv <env_name>          Print the value of the given environment variable\n");
    printf("  printenv all                 Print all environment variables\n");
    printf("  printenv -i <index>          Print variable by index (same as --index)\n\n");

    printf("  del <env_name>               Delete the given environment variable\n");
    printf("  del -i <index>               Delete variable by index (same as --index)\n\n");

    printf("  edit <env> <new_value>       Edit value of the environment variable\n");
    printf("  edit -i <index> <new_value>  Edit value by index (same as --index)\n");
    printf("  clear                        Clear all variables from the saved key list (optional command)\n");

    printf("\nExamples:\n");
    printf("  %s add username dai123\n", EXECUTE_FILE_NAME);
    printf("  %s list\n", EXECUTE_FILE_NAME);
    printf("  %s printenv all\n", EXECUTE_FILE_NAME);
    printf("  %s del username\n", EXECUTE_FILE_NAME);
    printf("  %s edit username new_value\n", EXECUTE_FILE_NAME);
    printf("  %s help\n", EXECUTE_FILE_NAME);

    return 0;
}


int command_add(int argc, char **argv)
{
    if (argc < 2) {
        LOG_DEBUG("Get %d arguments\n", argc);
        fprintf(stderr, "Usage: %s add <key> <value>\n", EXECUTE_FILE_NAME);
        return 1;
    }

    int ret = 0;
    const char *key = argv[0];
    const char *value = argv[1];

    LOG_DEBUG("key %s - value %s", key, value);
    ret = command__add_user_envvar(key, value);

    if (ret == 0) {
        ret = command__save_key(key);
    }

    if (ret == 0) {
       command_load_key_list();
    }

    return ret;
}


int command_list(int argc, char **argv)
{
    int ret = 0;
    for (int i = 0; i < pFile->total; i++) {
        printf("%d. %s\n", i+1, pFile->list[i]);
    }
    return 0;
}

int command_printenv(int argc, char **argv)
{
    if (argc < 1) {
        goto invalid_argument;
    }

    int ret = 0;
    const char *key = argv[0];

    if (strcmp(key, "-i") == 0 || strcmp(key, "--index") == 0) {
        int index = atoi(argv[1])-1;
        if (index && index < pFile->total) {
            ret = command__get_user_envvar(pFile->list[index]);
        } else {
            printf("Invalid index.\n"); 
        }
    } 
    else if (strcmp(key, "all") == 0) {
        // print all value
        for (int i = 0; i < pFile->total; i++) {
            ret = command__get_user_envvar(pFile->list[i]);
        }
    }
    else {
        command__get_user_envvar(key);
    }
    
    return ret;


invalid_argument:
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s printenv <env_name>          # Print the value of the given environment variable\n", EXECUTE_FILE_NAME);
    fprintf(stderr, "  %s printenv all                 # Print all environment variables\n", EXECUTE_FILE_NAME);
    fprintf(stderr, "  %s printenv -i <index>          # Print variable by index (same as --index)\n", EXECUTE_FILE_NAME);
    fprintf(stderr, "  %s printenv --index <index>     # Print variable by index\n", EXECUTE_FILE_NAME);
    return 1;
}

int command_delete(int argc, char **argv)
{
    if (argc < 1) {
        goto invalid_argument;
    }

    int ret = 0;
    const char *key = argv[0];

    if (strcmp(key, "-i") == 0 || strcmp(key, "--index") == 0) {
        int index = atoi(argv[1]);  // this silently converts invalid strings to 0
        if (index && index <= pFile->total) {
            ret = command__delete_user_envvar(pFile->list[index-1]);
            if (ret == 0) {
                key = pFile->list[index-1];
            }
        } else {
            printf("Invalid index.\n"); 
        }
    } 
    else {
        ret = command__delete_user_envvar(key);
    }

    // have deleted, but need to check whether we have deleted 
    // in the registry.
    if (ret == 0) {
        ret = command__get_user_envvar(key);
        if (!ret) { printf("Totally deleted %s from registry.\n", key); }
    }

    // delete totally success.
    if (ret == 0) {
        command__remove_key(key);
        command_load_key_list();
    }
    
    return ret;


invalid_argument:
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s del <env_name>          # Delete the value of the given environment variable\n", EXECUTE_FILE_NAME);
    fprintf(stderr, "  %s del -i <index>          # Delete variable by index (same as --index)\n", EXECUTE_FILE_NAME);
    fprintf(stderr, "  %s del --index <index>     # Delete variable by index\n", EXECUTE_FILE_NAME);
    return 1;
}

int command_edit(int argc, char **argv)
{
     if (argc < 2) {
        goto invalid_argument;
    }

    int ret = 0;
    const char *key = argv[0];

    if (strcmp(key, "-i") == 0 || strcmp(key, "--index") == 0) {
        int index = atoi(argv[1]);  // this silently converts invalid strings to 0
        const char *newvalue = argv[2];
        if (index && index <= pFile->total) {
            ret = command__edit_user_envvar(pFile->list[index-1], newvalue);
            if (ret == 0) {
                key = pFile->list[index-1];
            }
        } else {
            printf("Invalid index.\n"); 
        }
    } 
    else {
        const char *newvalue = argv[1];
        ret = command__edit_user_envvar(key, newvalue);
    }

    // have deleted, but need to check whether we have deleted 
    // in the registry.
    if (ret == 0) {
        ret = command__get_user_envvar(key);
    }
    
    return ret;


invalid_argument:
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s edit <env_name> <new_value>         # Edit the value of the given environment variable\n", EXECUTE_FILE_NAME);
    fprintf(stderr, "  %s edit -i <index> <new_value>         # Edit variable by index (same as --index)\n", EXECUTE_FILE_NAME);
    fprintf(stderr, "  %s edit --index <index> <new_value>    # Edit variable by index\n", EXECUTE_FILE_NAME);
    return 1;
}