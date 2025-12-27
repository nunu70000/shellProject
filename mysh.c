#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>
#include "command.h"
#include "token.h"
#define LINESIZE 2048 //Used in get_line()

typedef struct command cmd;

char *get_line(int fd) {
    /*
    Reads a line from the file refered to by fd.
    Analogous to standard library getline().
    Returns:
        NULL if fail
        A newly-allocated string containing the line if successful. Must be manually free()'d.
        On EOF, this returns an empty string.
    */
    char *line = malloc((LINESIZE+1) * sizeof(char));
    size_t buffer_size = (LINESIZE+1) * sizeof(char);
    size_t chars_read = 0;
    if (line == NULL) return NULL;
    while (1) {
        switch (read(fd, line+chars_read, sizeof(char))) {
            case -1: //Error
                perror("Error reading input");
                free(line);
                return NULL;
                break;
            case 0: //EOF
                goto conclusion;
            case 1:
                //Increase buffer size if required
                if (chars_read >= buffer_size - 1) {
                    buffer_size += LINESIZE * sizeof(char);
                    char *new_buffer = realloc(line, buffer_size);
                    if (new_buffer == NULL) {
                        perror("Error allocating memory while reading input");
                        free(line);
                        return NULL;
                    }
                    line = new_buffer;
                }

                if (line[chars_read++] == '\n') goto conclusion;
                continue;
        }
    }
    conclusion:
    line[chars_read] = '\0';
    return line;
}

void remove_comment(char *line) {
    char *comment_start = strstr(line, "#");
    if ( comment_start != NULL ) {
        *comment_start = '\0';
    }
}

void argument_add(struct string_list *args, char *argument) {
    char *wildcard_pos = NULL, *a = NULL, *b = NULL;
    if ( (wildcard_pos = strstr(argument, "*")) != NULL ) {
        b = wildcard_pos[1] == '\0' ? NULL : wildcard_pos + 1; //Set b to NULL if there are no characters after the wildcard

        //cd into the folder the wildcard refers to, if required
        char *last_slash_pos = strstr(argument,"/");
        char *next_slash_pos = NULL;
        DIR *wildcard_dir = NULL;
        char *wd = NULL; //If the working directory is changed, we must change it back once we are done.

        if (last_slash_pos != NULL) {
            while ( (next_slash_pos = strstr(last_slash_pos+1, "/")) != NULL) {
                last_slash_pos = next_slash_pos;
            }
            *last_slash_pos = '\0';
            if (last_slash_pos == argument) { //Special case: root directory (Ex: /*.txt)
                wildcard_dir = opendir("/");
                wd = getcwd(NULL, 0);
                if (wildcard_dir == NULL || chdir("/") == -1) {
                    free(wd);
                    perror("*: Error opening directory");
                    *last_slash_pos = '/';
                    string_list_add(args, strdup("/")); //Could not add files; adding argument to list as per assignment specification.
                    if (wildcard_dir != NULL) closedir(wildcard_dir);
                    return;
                }
            }
            else {
                wildcard_dir = opendir(argument);
                wd = getcwd(NULL, 0);
                if (wildcard_dir == NULL || chdir(argument) == -1) {
                    free(wd);
                    perror("*: Error opening directory");
                    *last_slash_pos = '/';
                    string_list_add(args, strdup(argument)); //Could not add files; adding argument to list as per assignment specification.
                    if (wildcard_dir != NULL) closedir(wildcard_dir);
                    return;
                }
            }
            *last_slash_pos = '/';
        }

        char *wildcard_str = (last_slash_pos == NULL) ? argument : last_slash_pos+1; //This is the string that contains only a*b.
        size_t a_length = 0;
        if ( (a_length = strcspn(wildcard_str, "*")) > 0 ) {
            a = strndup(wildcard_str, a_length);
        }


        //find all files that suit the requirement a*b
        /*Left this if statement in as a joke.
            English translation: if wildcard_dir is NULL (was not set earlier), set it to the current working directory. If it still NULL, then an error occurred.
        */
        if ( (wildcard_dir = (wildcard_dir == NULL) ? opendir(".") : wildcard_dir) == NULL ) {
            perror("Error opening directory");
            string_list_add(args, strdup(argument));
            free(a);
            return;
        }
        else {
            int at_least_one_file_added = 0;
            struct dirent *current_entry = NULL;
            while ((current_entry = readdir(wildcard_dir)) != NULL) {
                if ( current_entry->d_name[0] != '.' && (a == NULL || strncmp(current_entry->d_name, a, a_length) == 0) && (b == NULL || strstr(current_entry->d_name + a_length, b) != NULL) ) {
                    string_list_add(args, realpath(current_entry->d_name, NULL));
                    at_least_one_file_added = 1;
                }
            }
            if (!at_least_one_file_added) string_list_add(args, strdup(argument));
        }
        if (wd != NULL) { //working directory changed => go back to it
            if (chdir(wd) == -1) perror("Error restoring working directory");
            free(wd);
        }
        closedir(wildcard_dir);
        free(a); //b does not need to be freed.
    }
    else string_list_add(args, strdup(argument));
}

int command_get2(struct string_list *token_list, size_t list_continue_index, cmd *pipe_cmd2) {
    //Returns -1 on error, 1 on success
    if (list_continue_index >= token_list->length) {
        string_list_free(token_list);
        return -1;
    }
    struct string_list * args = string_list_create();

    if (args == NULL) {
        string_list_free(token_list);
        return -1;
    }

    cmd *cmd2 = pipe_cmd2;
    cmd2->cmd_name = strdup(token_list->list[list_continue_index++]);
    if (cmd2->cmd_name == NULL) {
        string_list_free(token_list);
        return -1;
    }

    //Parse arguments
    //exec(3):  The first argument, by convention, should point to the filename associated with the file being executed. This will be left blank and filled by command_run.
    string_list_add(args, NULL);

    while (list_continue_index < token_list->length) {

        switch (token_list->list[list_continue_index][0]) {
            case '<': //Redirect input
                if (list_continue_index+1 < token_list->length) {//Bounds check. If fail, do nothing with the token.
                    free(cmd2->input_redirect_file); //should never happen, but just in case.
                    cmd2->input_redirect_file = strdup(token_list->list[++list_continue_index]);
                }
                break;
            case '>': //Redirect output
                if (list_continue_index+1 < token_list->length) {//Bounds check. If fail, do nothing with the token.
                    free(cmd2->output_redirect_file); //should never happen, but just in case.
                    cmd2->output_redirect_file = strdup(token_list->list[++list_continue_index]);
                }
                break;
            case '|':
                //Disallow multiple pipe for now.
                fputs("Multiple pipe not supported. Treating 2nd+ pipes as arguments.", stderr);
                //fall through
            default: //Add the argument. Evaluate it to see if it is of the format a*b (wildcard).
                argument_add(args, token_list->list[list_continue_index]);
        }

        list_continue_index++;
    }
    string_list_add(args, NULL); //Add NULL terminator to argument list
    cmd2->args = args;
    string_list_free(token_list);
    return 1;
}


void command_free(cmd ** commands, size_t num_cmds); //forward declaration
int command_get(int fd, cmd **ret_cmds, int last_exit_status) {
    /*
    Reads from fd, parses for a command and its arguments. Modifies the command pointed to by ret_cmd to contain the relevant data.
    If interactive_mode is nonzero, gets user input from the terminal.
    Returns:
        1 if successful
        0 if EOF
        -1 if error
    */
    char *line = get_line(fd);
    if (line == NULL) return -1;
    if (line[0] == '\0') {
        free(line);
        return 0;
    }

    remove_comment(line);
    struct string_list *token_list = tokenize(line);
    free(line);

    if (token_list == NULL) return -1;
    if (token_list->length == 0) { //No possible tokens in input (Ex: input = "\n")
        string_list_free(token_list);
        return 1;
    }

    int conditional_and = strcmp(token_list->list[0], "and") == 0 ? 1 : 0;
    int conditional_or = strcmp(token_list->list[0], "or") == 0 ? 1 : 0;

    if ( (conditional_and && last_exit_status != 0) || (conditional_or && last_exit_status == 0) ) { //Command is and/or, and the condition failed.
        string_list_free(token_list);
        return -1;
    }

    if ( (conditional_and || conditional_or ) && token_list->length < 2) {//Not enough tokens for conditional statement. (Ex: input= "and\n")
        string_list_free(token_list);
        return -1;
    }

    struct string_list * args = string_list_create();

    if (args == NULL) {
        string_list_free(token_list);
        return -1;
    }
    cmd *cmd1 = ret_cmds[0];
    size_t index = (conditional_and || conditional_or) ? 1 : 0;
    cmd1->cmd_name = strdup(token_list->list[index++]);

    //Parse arguments
    //exec(3):  The first argument, by convention, should point to the filename associated with the file being executed. This will be left blank and filled by command_run.
    string_list_add(args, NULL);

    for (; index < token_list->length; index++) {

        switch (token_list->list[index][0]) {
            case '<': //Redirect input
                if (index+1 < token_list->length && cmd1->input_redirect_file == NULL) {//Bounds check. If fail, do nothing with the token.
                    cmd1->input_redirect_file = strdup(token_list->list[++index]);
                    if (cmd1->input_redirect_file == NULL) goto error;
                }
                break;
            case '>': //Redirect output
                if (index+1 < token_list->length && cmd1->output_redirect_file == NULL) {//Bounds check. If fail, do nothing with the token.
                    cmd1->output_redirect_file = strdup(token_list->list[++index]);
                    if (cmd1->output_redirect_file == NULL) goto error;
                }
                break;
            case '|':
                string_list_add(args, NULL); //Add NULL terminator to argument list
                cmd1->args = args;
                return command_get2(token_list, index+1, ret_cmds[1]);
            error:
                perror("Error getting arguments");
                command_free(ret_cmds,2);
                string_list_free(args);
                string_list_free(token_list);
                return -1;
            default: //Add the argument. Evaluate it to see if it is of the format a*b (wildcard).
                argument_add(args, token_list->list[index]);
        }
    }
    string_list_add(args, NULL); //Add NULL terminator to argument list
    cmd1->args = args;
    string_list_free(token_list);
    return 1;
}

void command_free(cmd ** commands, size_t num_cmds) {//Frees all data relevant to commands, but not the commands itself (as it is on the stack).
    long cmd_idx = num_cmds;
    while (--cmd_idx >= 0) {
        cmd * c = commands[cmd_idx];
        free(c->cmd_name);
        c->cmd_name = NULL;
        string_list_free(c->args);
        c->args = NULL;
        if (c->input_redirect_file != c->output_redirect_file) free(c->input_redirect_file); //if condition should always be true, but is here to ensure safety
        c->input_redirect_file = NULL;
        free(c->output_redirect_file);
        c->output_redirect_file = NULL;
        close(c->input_redirect_fd);
        c->input_redirect_fd = -1;
        close(c->output_redirect_fd);
        c->output_redirect_fd = -1;
    }
}
int main(int argc, char **argv) {
    int using_file = (argc == 2) ? 1 : 0;
    int interactive_mode = (isatty(STDIN_FILENO)) ? 1 : 0;
    int last_exit_status = 0;
    cmd commands[2] = {
        {NULL, NULL, NULL, NULL, NULL, -1, -1},
        {NULL, NULL, NULL, NULL, NULL, -1, -1}
    };
    cmd *command_pointer[2] = {
        &(commands[0]),
        &(commands[1])
    };

    if (!interactive_mode || using_file) {
        if (using_file) {
            int fd = open(argv[1], O_RDONLY);
            if (fd == -1) {
                perror("Failed to open file.");
                return EXIT_FAILURE;
            }
            if (dup2(fd, STDIN_FILENO) == -1) {
                close(fd);
                perror("Failed to open file.");
                return EXIT_FAILURE;
            }
            close(fd);
        }
        while (1) {
            switch (command_get(STDIN_FILENO, command_pointer, last_exit_status)) {
                case 0: //EOF
                    command_free(command_pointer, 2);
                    return EXIT_SUCCESS;
                case 1: //Success
                    if (commands[0].cmd_name != NULL) last_exit_status = command_run(command_pointer, 2);
                    //fall through
                default:
                    command_free(command_pointer, 2);
            }
        }
        return EXIT_SUCCESS;
    }

    puts("hi, welcome to mysh");
    while (1) {
        printf("mysh> ");
        fflush(stdout);
        if (command_get(STDIN_FILENO, command_pointer, last_exit_status) != -1 && commands[0].cmd_name != NULL) last_exit_status = command_run(command_pointer, 2);
        command_free(command_pointer, 2);
    }
    return EXIT_SUCCESS;
}
