#ifndef __COMMAND_H__
#define __COMMAND_H__

#define EXECUTE_FILE_NAME   "./envman"
#define DOTFILE_NAME        ".env"

#define MAX_LIST_MEMBERS    100

typedef int (*CommandHandler)(int argc, char **argv);

typedef struct {
    const char *name;
    CommandHandler func;
    int min_args;
} CommandEntry_t;


typedef struct {
    char *list[MAX_LIST_MEMBERS];
    int total;
} FileHandler_t;

const extern CommandEntry_t *p_CommandTable;
int command_load_key_list(void);
int command_get_num_commands(void);

// Command execute
int command_help(int argc, char **argv);
int command_add(int argc, char **argv);
int command_list(int argc, char **argv);
int command_printenv(int argc, char **argv);
int command_delete(int argc, char **argv);
int command_edit(int argc, char **argv);

#endif