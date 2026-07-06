#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_LINE 1024
#define MAX_ARGS 100
#define MAX_PROMPT 100
#define MAX_PATH 1024

struct Command
{
    char *command;
    int argc;
    char *args[MAX_ARGS];

    char *input_file;
    char *output_file;

    char suffix;
};

void init_command(struct Command *command);
void add_argument(struct Command *command, char *token);
void parse_command(char line[], struct Command *command);

void builtin_pwd(void);
void builtin_cd(struct Command *command);
void builtin_prompt(struct Command *command, char prompt[]);
int run_builtin(struct Command *command, char prompt[]);

void execute_command(struct Command *command);

void init_command(struct Command *command)
{
    command->command = NULL;
    command->argc = 0;
    command->input_file = NULL;
    command->output_file = NULL;
    command->suffix = ' ';

    for (int i = 0; i < MAX_ARGS; i++)
    {
        command->args[i] = NULL;
    }
}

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

void parse_command(char line[], struct Command *command)
{
    init_command(command);

    char *token = strtok(line, " ");

    while (token != NULL)
    {
        if (strcmp(token, "<") == 0)
        {
            token = strtok(NULL, " ");

            if (token != NULL)
            {
                command->input_file = token;
            }
            else
            {
                fprintf(stderr, "Missing input file\n");
            }
        }
        else if (strcmp(token, ">") == 0)
        {
            token = strtok(NULL, " ");

            if (token != NULL)
            {
                command->output_file = token;
            }
            else
            {
                fprintf(stderr, "Missing output file\n");
            }
        }
        else if (strcmp(token, "&") == 0)
        {
            command->suffix = '&';
        }
        else
        {
            add_argument(command, token);
        }

        token = strtok(NULL, " ");
    }
}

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

int run_builtin(struct Command *command, char prompt[])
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

    return 0;
}

void execute_command(struct Command *command)
{
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
    }
    else if (pid == 0)
    {
        execvp(command->command, command->args);
        perror("execvp");
        exit(EXIT_FAILURE);
    }
    else
    {
        waitpid(pid, NULL, 0);
    }
}

int main(void)
{
    char line[MAX_LINE];
    char prompt[MAX_PROMPT] = "shell";
    struct Command command;

    while (1)
    {
        printf("%s> ", prompt);
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        parse_command(line, &command);

        if (run_builtin(&command, prompt))
        {
            continue;
        }

        execute_command(&command);
    }

    return 0;
}