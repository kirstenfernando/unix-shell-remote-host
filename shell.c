#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <glob.h>
#include <sys/types.h>
#include <sys/wait.h>

/* constants */
#define MAX_LINE 1024
#define MAX_ARGS 100
#define MAX_PROMPT 100
#define MAX_PATH 1024
#define MAX_COMMANDS 100
#define MAX_HISTORY 100

/* stores one command */
struct Command
{
    char *command;                 /* command name */
    int argc;                      /* number of args */
    char *args[MAX_ARGS];          /* args for execvp */

    char *input_file;              /* input file */
    char *output_file;             /* output file */

    char *error_file;               /* error output file */	
    char suffix;                   /* normal or background */
};

/* function list */

/* function prototypes */
void init_command(struct Command *command);
void add_argument(struct Command *command, char *token);
int is_operator(char *token);
void parse_operator(struct Command *command, char *token, char **next_token);
void parse_command(char line[], struct Command *command);

void builtin_pwd(void);
void builtin_cd(struct Command *command);
void builtin_prompt(struct Command *command, char prompt[]);
int run_builtin(struct Command *command, char prompt[], char history[][MAX_LINE], int history_count);

void execute_command(struct Command *command);
void handle_sigchld(int signal);

void redirect_streams(struct Command *command);
void execute_pipeline(struct Command commands[], int start, int command_count);
void execute_commands(struct Command commands[], int command_count, char prompt[], char history[][MAX_LINE], int history_count);

void expand_wildcards(struct Command *command);


/* 2d array */
void add_history(char history[][MAX_LINE], int *history_count, char line[]);
void show_history(char history[][MAX_LINE], int history_count);

int parse_line(char line[], struct Command commands[]);

/* reset a Command structure before parsing a new line */
void init_command(struct Command *command)
{
    command->command = NULL;
    command->argc = 0;
    command->input_file = NULL;
    command->output_file = NULL;
    command->error_file = NULL;
    command->suffix = ' ';

    for (int i = 0; i < MAX_ARGS; i++)
    {
        command->args[i] = NULL;
    }
}

/* add a normal argument into the command's argument list */
void add_argument(struct Command *command, char *token)
{
    if (command->argc < MAX_ARGS - 1)
    {
        command->args[command->argc] = token;
        command->argc++;
        command->args[command->argc] = NULL;

        if (command->command == NULL)
        {
            command->command = token;
        }
    }
    else
    {
        fprintf(stderr, "Too many arguments\n");
    }
}

/* get filename after redirection operator */
char *get_filename(char **next_token, const char *message)
{
    *next_token = strtok(NULL, " ");

    if (*next_token != NULL)
    {
        return *next_token;
    }

    fprintf(stderr, "%s\n", message);
    return NULL;
}

/* check whether a token is a shell operator */
int is_operator(char *token)
{
    return strcmp(token, "<") == 0 ||
           strcmp(token, ">") == 0 ||
           strcmp(token, "2>") == 0 ||
           strcmp(token, "&") == 0 ||
           strcmp(token, "|") == 0;
}

/* handle <, >, 2>, & and | */
void parse_operator(struct Command *command, char *token, char **next_token)
{
    if (strcmp(token, "<") == 0)
    {
        command->input_file = get_filename(next_token, "missing input file");
    }
    else if (strcmp(token, ">") == 0)
    {
        command->output_file = get_filename(next_token, "missing output file");
    }
    else if (strcmp(token, "2>") == 0)
    {
        command->error_file = get_filename(next_token, "missing error file");
    }
    else if (strcmp(token, "&") == 0)
    {
        command->suffix = '&';
    }
    else if (strcmp(token, "|") == 0)
    {
        command->suffix = '|';
    }
}

/* convert the input line into a command structure */
void parse_command(char line[], struct Command *command)
{
    init_command(command);

    char *token = strtok(line, " ");

    while (token != NULL)
    {
        if (is_operator(token))
        {
            parse_operator(command, token, &token);
        }
        else
        {
            add_argument(command, token);
        }

        token = strtok(NULL, " ");
    }
}

/* pwd command */
void builtin_pwd(void)
{
    char cwd[MAX_PATH];

    if (getcwd(cwd, sizeof(cwd)) != NULL)
    {
        printf("%s\n", cwd);
    }
    else
    {
        perror("pwd");
    }
}

/* cd command */
void builtin_cd(struct Command *command)
{
    if (command->args[1] == NULL)
    {
        if (chdir(getenv("HOME")) != 0)
        {
            perror("cd");
        }
    }
    else
    {
        if (chdir(command->args[1]) != 0)
        {
            perror("cd");
        }
    }
}

/* prompt command */
void builtin_prompt(struct Command *command, char prompt[])
{
    if (command->args[1] != NULL)
    {
        strncpy(prompt, command->args[1], MAX_PROMPT - 1);
        prompt[MAX_PROMPT - 1] = '\0';
    }
    else
    {
        printf("Usage: prompt name\n");
    }
}

/* check and run shell built in commands */
int run_builtin(struct Command *command, char prompt[], char history[][MAX_LINE], int history_count)
{
    if (command->command == NULL)
    {
        return 1;
    }

    if (strcmp(command->command, "exit") == 0)
    {
        exit(0);
    }

    if (strcmp(command->command, "pwd") == 0)
    {
        builtin_pwd();
        return 1;
    }

    if (strcmp(command->command, "cd") == 0)
    {
        builtin_cd(command);
        return 1;
    }

    if (strcmp(command->command, "prompt") == 0)
    {
        builtin_prompt(command, prompt);
        return 1;
    }

    if (strcmp(command->command, "history") == 0)
    {
        show_history(history, history_count);
        return 1;
    }

    return 0;
}

/* handle input, output and error redirection */
void redirect_streams(struct Command *command)
{
    if (command->input_file != NULL)
    {
        FILE *file = freopen(command->input_file, "r", stdin);

        if (file == NULL)
        {
            perror("input redirection");
            exit(EXIT_FAILURE);
        }
    }

    if (command->output_file != NULL)
    {
        FILE *file = freopen(command->output_file, "w", stdout);

        if (file == NULL)
        {
            perror("output redirection");
            exit(EXIT_FAILURE);
        }
    }

    if (command->error_file != NULL)
    {
        FILE *file = freopen(command->error_file, "w", stderr);

        if (file == NULL)
        {
            perror("error redirection");
            exit(EXIT_FAILURE);
        }
    }
}

/* run external command */
void execute_command(struct Command *command)
{
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
    }

    else if (pid == 0)
    {
        /* redirect stdin */
        redirect_streams(command);
        expand_wildcards(command);

        execvp(command->command, command->args);
        perror("execvp");
        exit(EXIT_FAILURE);
}

    else
    {
        if (command->suffix == '&')
        {
            printf("[background pid %d]\n", pid);
        }
        else
        {
            waitpid(pid, NULL, 0);
        }
    }
}

/* clean finished background children */
void handle_sigchld(int signal)
{
    (void)signal;

    int status;

    while (waitpid(-1, &status, WNOHANG) > 0)
    {
    }
}

/* parse full input line */
int parse_line(char line[], struct Command commands[])
{
    int command_count = 0;

    char *save_semi;
    char *line_part = strtok_r(line, ";", &save_semi);

    while (line_part != NULL && command_count < MAX_COMMANDS)
    {
        char *save_pipe;
        char *command_text = strtok_r(line_part, "|", &save_pipe);

        while (command_text != NULL && command_count < MAX_COMMANDS)
        {
            while (*command_text == ' ')
            {
                command_text++;
            }

            parse_command(command_text, &commands[command_count]);

            command_text = strtok_r(NULL, "|", &save_pipe);

            if (commands[command_count].command != NULL)
            {
                if (command_text != NULL)
                {
                    commands[command_count].suffix = '|';
                }

                command_count++;
            }
        }

        line_part = strtok_r(NULL, ";", &save_semi);
    }

    return command_count;
}

/* run commands connected by pipes */
void execute_pipeline(struct Command commands[], int start, int command_count)
{
    int end = start;

    while (end < command_count - 1 && commands[end].suffix == '|')
    {
        end++;
    }

    int total_commands = end - start + 1;
    int pipe_fd[MAX_COMMANDS - 1][2];
    pid_t pid;

    for (int i = 0; i < total_commands - 1; i++)
    {
        if (pipe(pipe_fd[i]) < 0)
        {
            perror("pipe");
            return;
        }
    }

    for (int i = 0; i < total_commands; i++)
    {
        pid = fork();

        if (pid < 0)
        {
            perror("fork");
            return;
        }

        if (pid == 0)
        {
            /* connect stdin to previous pipe */
            if (i > 0)
            {
                dup2(pipe_fd[i - 1][0], STDIN_FILENO);
            }

            /* connect stdout to next pipe */
            if (i < total_commands - 1)
            {
                dup2(pipe_fd[i][1], STDOUT_FILENO);
            }

            /* close all pipe ends */
            for (int j = 0; j < total_commands - 1; j++)
            {
                close(pipe_fd[j][0]);
                close(pipe_fd[j][1]);
            }

            redirect_streams(&commands[start + i]);
            expand_wildcards(&commands[start + 1]);


            execvp(commands[start + i].command, commands[start + i].args);
            perror("execvp");
            exit(EXIT_FAILURE);
        }
    }

    /* parent closes all pipe ends */
    for (int i = 0; i < total_commands - 1; i++)
    {
        close(pipe_fd[i][0]);
        close(pipe_fd[i][1]);
    }

    /* parent waits for all children */
    for (int i = 0; i < total_commands; i++)
    {
        wait(NULL);
    }
}

/* expand * and ? in arguments */
void expand_wildcards(struct Command *command)
{
    char *new_args[MAX_ARGS];
    int new_argc = 0;

    for (int i = 0; command->args[i] != NULL && new_argc < MAX_ARGS - 1; i++)
    {
        if (strchr(command->args[i], '*') != NULL || strchr(command->args[i], '?') != NULL)
        {
            glob_t matches;

            if (glob(command->args[i], 0, NULL, &matches) == 0)
            {
                for (size_t j = 0; j < matches.gl_pathc && new_argc < MAX_ARGS - 1; j++)
                {
                    new_args[new_argc] = matches.gl_pathv[j];
                    new_argc++;
                }
            }
            else
            {
                new_args[new_argc] = command->args[i];
                new_argc++;
            }
        }
        else
        {
            new_args[new_argc] = command->args[i];
            new_argc++;
        }
    }

    new_args[new_argc] = NULL;

    for (int i = 0; i <= new_argc; i++)
    {
        command->args[i] = new_args[i];
    }

    command->argc = new_argc;
}

/* run parsed commands */
void execute_commands(struct Command commands[], int command_count, char prompt[], char history[][MAX_LINE], int history_count)
{
    for (int i = 0; i < command_count; i++)
    {
        if (commands[i].suffix == '|' && i + 1 < command_count)
        {
            int end = i;

            while (end < command_count - 1 && commands[end].suffix == '|')
            {
                end++;
            }

            execute_pipeline(commands, i, command_count);

            i = end;
            continue;
        }

        if (run_builtin(&commands[i], prompt, history, history_count))
        {
            continue;
        }

        execute_command(&commands[i]);
    }
}

/* save command in history */
void add_history(char history[][MAX_LINE], int *history_count, char line[])
{
    if (line[0] == '\0')
    {
        return;
    }

    if (*history_count < MAX_HISTORY)
    {
        strncpy(history[*history_count], line, MAX_LINE - 1);
        history[*history_count][MAX_LINE - 1] = '\0';
        (*history_count)++;
    }
    else
    {
        for (int i = 1; i < MAX_HISTORY; i++)
        {
            strcpy(history[i - 1], history[i]);
        }

        strncpy(history[MAX_HISTORY - 1], line, MAX_LINE - 1);
        history[MAX_HISTORY - 1][MAX_LINE - 1] = '\0';
    }
}

/* show command history */
void show_history(char history[][MAX_LINE], int history_count)
{
    for (int i = 0; i < history_count; i++)
    {
        printf("%d  %s\n", i + 1, history[i]);
    }
}

/* main shell loop */
int main(void)
{
    char line[MAX_LINE];
    char prompt[MAX_PROMPT] = "shell";
    
    char history[MAX_HISTORY][MAX_LINE];
    int history_count = 0;

    struct Command commands[MAX_COMMANDS];

    signal(SIGCHLD, handle_sigchld);

    while (1)
    {
        printf("%s> ", prompt);
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        add_history(history, &history_count, line);

        int command_count = parse_line(line, commands);

        execute_commands(commands, command_count, prompt, history, history_count);
    }

    return 0;
}
