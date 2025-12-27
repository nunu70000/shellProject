#include "token.h" //For struct string_list
struct command {
    char *                  cmd_name; //Name of the command.
    void *                  (*fp) (void *); //Pointer to the command, if needed. This will be NULL for generated structures. It is only non-NULL for built-in commands.
    struct string_list *    args; //Must begin with filename and be terminated with a NULL pointer
    char *                  input_redirect_file;
    char *                  output_redirect_file;
    /*Variables set by run_command(). These exist so that they can be used with close(2) after execution. */
    int                     input_redirect_fd;
    int                     output_redirect_fd;
};

struct conditional_command {
    struct command command; //Runs h
    int exit_status;
};

void * cd(void * path);
void * pwd(void * arg);
void * which(void * program_name);
void * exit_success(void * arg);
void * exit_fail(void * args);
int command_run(struct command ** commands, size_t num_cmds);
