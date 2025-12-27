#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <stdio.h>
#include <wait.h>
#include "command.h"
typedef struct command cmd;
char *path_name_get(struct command *c); //forward declaration

cmd built_in_commands[] = {
    {"cd", cd, NULL, NULL, NULL, -1, -1},
    {"pwd", pwd, NULL, NULL, NULL, -1, -1},
    {"which", which, NULL, NULL, NULL, -1, -1},
    {"exit", exit_success, NULL, NULL, NULL, -1, -1},
    {"die", exit_fail, NULL, NULL, NULL, -1, -1},
};

int argc_get(void *arg) {
    int i = -1;
    char **arguments = (char **) arg;
    while (arguments[++i] != NULL);
    return i;
}

void * cd(void * path_arg) {
    if (argc_get(path_arg) > 2) return (void *)(intptr_t)-1;
    char *path = ((char **)path_arg)[1];
    /*
    Returns:
        The return value of chdir(3).
    */
    intptr_t cmd_status = chdir(path);
    if (cmd_status == -1) {
        perror("cd");
    }
    return (void *)(intptr_t)cmd_status;
}

void * pwd(void * unused_arg) {
    /*
    Returns:
        -1 if error
        0 if success
    */
    if (argc_get(unused_arg) > 1) return (void *)(intptr_t)-1;
    char *wd = getcwd(NULL, 0);
    if (wd == NULL) {
        perror("pwd");
        return (void *)(intptr_t)-1;
    }
    puts(wd);
    free(wd);
    return (void *)(intptr_t)0;
}

void * which(void * program_name) {
    /*
    Returns:
        -1 on fail
        0 on success
    */
    //Print nothing on failure
    //Remember that the first real arg is in index 1
    if (argc_get(program_name) > 2) return (void *)(intptr_t)-1;
    char *prog_name = ( (char **)program_name )[1];
    //Make sure program is not a built-in
    for (size_t i = 0; i < sizeof(built_in_commands) / sizeof(cmd); i++) {
        if (strcmp(built_in_commands[i].cmd_name, prog_name) == 0) {
            return (void *)(intptr_t)-1;
        }
    }

    if (strstr(prog_name, "/") != NULL && access(prog_name, X_OK) == 0) {
        puts(prog_name);
        return (void *)(intptr_t)0;
    }

    cmd c = {
        .cmd_name = prog_name
    };
    char * cmd_path = path_name_get(&c);
        if (cmd_path != NULL) {
            puts(cmd_path);
            free(cmd_path);
            return (void *)(intptr_t)0;
        }
    return (void *)(intptr_t)-1;
}

void * exit_success(void * unused_arg) {
    puts("bye, exiting mysh...");
    exit(EXIT_SUCCESS);
    return NULL; //Should not ever reach this.
}

void * exit_fail(void * args) {
    //Print every arg, separated by spaces, then exit.
    size_t arg_idx = 1;
    char *current_arg = NULL;
    while ( (current_arg = ((char**)args)[arg_idx++]) != NULL) printf("%s ", current_arg);
    printf("\n");
    exit(EXIT_FAILURE);
    return NULL; //Should not ever reach this.
}


int redirect_input_fd(int fd) {
    if (fd == -1) {
        fprintf(stderr, "Error redirecting input\n");
        return -1;
    }
    if (dup2(fd, STDIN_FILENO) == -1) {
        close(fd);
        perror("Error redirecting input");
        return -1;
    }
    close(fd);
    return 0;
}

int redirect_input(struct command *c) {
    if (c->input_redirect_file == NULL && c->input_redirect_fd == -1) return 0;
    if (c->input_redirect_fd == -1) c->input_redirect_fd = open(c->input_redirect_file, O_RDONLY);
    return redirect_input_fd(c->input_redirect_fd);
}

int redirect_output_fd(int fd) {
    if (fd == -1) {
        fprintf(stderr, "Error redirecting output\n");
        return -1;
    }
    if (dup2(fd, STDOUT_FILENO) == -1) {
        close(fd);
        perror("Error redirecting output");
        return -1;
    }
    close(fd);
    return 0;
}

int redirect_output(struct command *c) {
    if (c->output_redirect_file == NULL && c->output_redirect_fd == -1) return 0;
    if (c->output_redirect_fd == -1) c->output_redirect_fd = open(c->output_redirect_file, O_WRONLY|O_CREAT, S_IRUSR|S_IWUSR|S_IRGRP);
    return redirect_output_fd(c->output_redirect_fd);
}

char *path_name_get(struct command *c) {
    /*
    Searches PATHs to find the file path to the specified program.
    Returns:
        NULL if nonexistent
        A newly-allocated string containing the file path if successful
    */
    char * prog_name = c->cmd_name;
    char * paths[] = {"/usr/local/bin/", "/usr/bin/", "/bin/"};
    size_t name_length = strlen(prog_name);
    for (size_t i = 0; i < sizeof(paths)/sizeof(char*); i++) { //Search the PATHs
        size_t path_length = strlen(paths[i]);
        char *cmd_path = malloc( (path_length + name_length + 1) * sizeof(char) );
        if (cmd_path == NULL) return (void *)(intptr_t)-1;
        memcpy(cmd_path, paths[i], path_length*sizeof(char)); //Copy the path and append the command name to it
        memcpy(cmd_path+(path_length*sizeof(char)), prog_name, (name_length+1)*sizeof(char));
        if (access(cmd_path, X_OK) == 0) {
            return cmd_path;
        }
        free(cmd_path);
    }
    return NULL;
}

int command_run(struct command ** commands, size_t num_cmds) {
    /*
    Returns:
        For non built-in commands: The exit status of the command executed.
        For built-in commands: The specified return values of each corresponding function.
        On error, -1.
    */
    if (num_cmds > 2) {
        fputs("More than 2 commands not supported.", stderr);
        return -1;
    }
    int pipefd[2] = {-1, -1};
    if (commands[1]->cmd_name == NULL) num_cmds = 1;
    else { //Make the pipe
        if (pipe(pipefd) == -1) {
            perror("Failed creating pipe");
            return -1;
        }
        commands[0]->output_redirect_fd = pipefd[1];
        commands[1]->input_redirect_fd = pipefd[0];
        commands[0]->output_redirect_file = NULL;
        commands[1]->input_redirect_file = NULL; //ensure redirections are not changed
    }
    for (size_t i = 0; i < num_cmds; i++) {
        cmd *c = commands[i];
        if (c->cmd_name == NULL) return 0; //No command.

        int stdin_fd = -1, stdout_fd = -1;
        for (size_t i = 0; i < sizeof(built_in_commands) / sizeof(cmd); i++) {
            if (strcmp(built_in_commands[i].cmd_name, c->cmd_name) == 0) {

                if (c->input_redirect_file != NULL) {
                    if ( (stdin_fd = dup(STDIN_FILENO)) == -1 ) {
                        perror("Error redirecting input");
                    }
                    else if (redirect_input(c) == -1) {
                        close(stdin_fd);
                        stdin_fd = -1;
                        perror("Error redirecting input");
                    }
                }

                if (c->output_redirect_file != NULL) {
                    if ( (stdout_fd = dup(STDOUT_FILENO)) == -1 ) {
                        perror("Error redirecting output");
                    }
                    else if (redirect_output(c) == -1) {
                        close(stdout_fd);
                        stdout_fd = -1;
                        perror("Error redirecting output");
                    }
                }

                int retval = (int)(intptr_t)built_in_commands[i].fp(c->args->list);
                if (stdin_fd != -1) {
                    dup2(stdin_fd, STDIN_FILENO);
                    close(stdin_fd);
                }
                if (stdout_fd != -1) {
                    dup2(stdout_fd, STDOUT_FILENO);
                    close(stdout_fd);
                }
                if (pipefd[0] != -1 && pipefd[1] != -1) {
                    close(pipefd[0]);
                    close(pipefd[1]);
                }
                return retval;
            }
        }

        pid_t pid = fork();
        switch (pid) {
            case -1:
                perror("Fork error");
                break;
            case 0:
                if (pipefd[0] != -1 && pipefd[1] != -1) {
                    if (i == 0) close(pipefd[0]);
                    else close(pipefd[1]); //close the end of the pipe that the current command doesn't need
                }
                if (redirect_input(c) == -1 || redirect_output(c) == -1) {
                   exit(EXIT_FAILURE);
                }

                if (strstr(c->cmd_name, "/") != NULL) { //If given a path to an executable
                    if (access(c->cmd_name, X_OK) == 0) {
                        c->args->list[0] = c->cmd_name;
                        execv(c->cmd_name, c->args->list);
                        c->args->list[0] = NULL;
                    }
                    else {
                        fprintf(stderr, "%s: ", c->cmd_name);
                        perror("Unknown command");
                        exit(EXIT_FAILURE);
                    }
                }

                char * cmd_path = path_name_get(c);
                if (cmd_path != NULL) {
                    c->args->list[0] = cmd_path;
                    if (execv(cmd_path, c->args->list) == -1) {
                        perror("Error executing command");
                        exit(EXIT_FAILURE);
                    }
                    free(cmd_path);
                }

                fprintf(stderr, "%s: ", c->cmd_name);
                perror("Unknown command");
                exit(EXIT_FAILURE);
                break;
        }
    }
    if (pipefd[0] != -1) close(pipefd[0]);
    if (pipefd[1] != -1) close(pipefd[1]);
    for (size_t i = 0; i < num_cmds; i++) {
        int wstatus = 0;
        wait(&wstatus);
        if (i == num_cmds-1) {
            return WIFEXITED(wstatus) ? WEXITSTATUS(wstatus) : -1;
        }
    }
    return -1;
}
