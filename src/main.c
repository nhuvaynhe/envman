#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "command.h"
#include "mylog.h"

#define MAX_ARGS 10

typedef struct {
    char *command;
    char **args;
    int arg_count;
} ParsedCommand_t;

static void nvn__parse(char *str, ParsedCommand_t *pCommand)
{
    static const char *ws = " \t\n"; // Whitespace characters that separate tokens

    // Extract command
    pCommand->command = str;
    str += strcspn(str, ws);
    if (*str) {
        *str++ = 0;
    }

    // Extract arguments
    pCommand->args = malloc(MAX_ARGS * sizeof(char *));
    if (!pCommand->args) {
        fprintf(stderr, "Memory allocation failed\n");
        return;
    }
    
    int arg_idx = 0;
    while (*str && arg_idx < MAX_ARGS) {
        // Skip leading whitespace
        str += strspn(str, ws);
        if (!*str) 
            break;

        // handle case user type " " for string
        while (*(str) == '\"') { 
            str++;  
        }
        pCommand->args[arg_idx] = str;

        str += strcspn(str, ws);

        // handle case user type " " for string
        while (*(str-1) == '\"') {
            *(str-1) = '\n';
            str--;
        }
        if (*str) {
            *str++ = 0;
        }

        arg_idx++;
    }

    pCommand->arg_count = arg_idx;

    LOG_DEBUG("you type command \"%s\" with %d arguments.", pCommand->command, pCommand->arg_count);
    for(int i = 0; i < pCommand->arg_count; i++) {
        LOG_DEBUG(" %d: %s", i, pCommand->args[i]);
    }
}

static int nvn__find_and_execute(ParsedCommand_t *pCommand)
{
    const char *user_command = pCommand->command;
    int num_commands = command_get_num_commands();

    if (strcmp(user_command, "exit") == 0) {
        exit(0);    // close program
    }

    for (int i = 0; i < num_commands; i++) {
        if (strcmp(user_command, p_CommandTable[i].name) == 0) {
            // Check if enough arguments are given
            if (pCommand->arg_count < p_CommandTable[i].min_args) {
                fprintf(stderr, "Error: '%s' needs at least %d argument(s)\n",
                        user_command, p_CommandTable[i].min_args);
            }

            // Call the handler, passing only args after command
            return p_CommandTable[i].func(pCommand->arg_count, pCommand->args);
        }
    }

    fprintf(stderr, "Unknown command: %s\n\n", user_command);
    return 1;
}


int main(int argc, char **argv)
{
    command_load_key_list();

    if (argc > 1) {
        ParsedCommand_t pCommand = {
            .command = argv[1],
            .args = &argv[2],
            .arg_count = argc-1,
        };
        nvn__find_and_execute(&pCommand);
    } 
    else {
        // jump into interactive mode
        printf("You are entered interactive mode. For more information, type \"help\"");

        while(1) {
            printf("\n> ");

            char command[512];
            if (fgets(command, 40, stdin))
            {
                ParsedCommand_t pCommand;
                nvn__parse(command, &pCommand);

                nvn__find_and_execute(&pCommand);
            }
        }
    }

    return 0;
}