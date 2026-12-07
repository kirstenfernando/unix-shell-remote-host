#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <termios.h>
#include <glob.h>
#include <sys/types.h>
#include <sys/wait.h>

/* constants */
#define MAX_LINE 8192
#define MAX_ARGS 1000
#define MAX_COMMANDS 100
#define MAX_HISTORY 100
#define MAX_PROMPT 100
#define MAX_PATH 1024

/* global variables */
char *current_prompt = NULL;
volatile sig_atomic_t foreground_running = 0;

/* data structures */
struct Command
{
    char *command;                 /* command name */
    int argc;                      /* number of args */
    char *args[MAX_ARGS];          /* args for execvp */

    char *input_file;              /* input file */
    char *output_file;             /* output file */

    char *error_file;              /* error output file */	
    char suffix;                   /* normal, background or pipe */
};

/* enumerations */
enum RedirectState
{
    REDIRECT_NONE,
    REDIRECT_INPUT,
    REDIRECT_OUTPUT,
    REDIRECT_ERROR
};

/* function prototypes */
/* parser */
void init_command(struct Command *command);
void add_argument(struct Command *command, char *token);
int is_whitespace(char c);
void process_token(struct Command *command, char *token, enum RedirectState *pending_redirect);
void check_redirect_error(enum RedirectState pending_redirect);
void parse_command(char line[], struct Command *command);
int parse_line(char line[], struct Command commands[]);

/* built in commands */
void builtin_pwd(void);
void builtin_cd(struct Command *command);
void builtin_prompt(struct Command *command, char prompt[]);
int run_builtin(struct Command *command, char prompt[], char history[][MAX_LINE], int history_count);

/* history */
void add_history(char history[][MAX_LINE], int *history_count, char line[]);
void show_history(char history[][MAX_LINE], int history_count);
int recall_last_command(char history[][MAX_LINE], int history_count, char line[]);
int recall_prefix_command(char history[][MAX_LINE], int history_count, char line[]);
int recall_history(char history[][MAX_LINE], int index, char line[]);
int recall_number_command(char history[][MAX_LINE], int history_count, char line[]);

/* command execution */
void expand_wildcards(struct Command *command);
void redirect_streams(struct Command *command);
void execute_command(struct Command *command);
void execute_pipeline(struct Command commands[], int start, int command_count);
void execute_commands(struct Command commands[], int command_count, char prompt[], char history[][MAX_LINE], int history_count);

/* signals */
void handle_sigchld(int signal);
void ignore_signal(int signal);

/* terminal input */
int read_line(char line[], int size, char prompt[], char history[][MAX_LINE], int history_count);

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

/* check space or tab */
int is_whitespace(char c)
{
    return c == ' ' || c == '\t';
}

/* process one completed token */
void process_token(struct Command *command, char *token, enum RedirectState *pending_redirect)
{
    if (*pending_redirect == REDIRECT_INPUT)
    {
        command->input_file = token;
        *pending_redirect = REDIRECT_NONE;
    }
    else if (*pending_redirect == REDIRECT_OUTPUT)
    {
        command->output_file = token;
        *pending_redirect = REDIRECT_NONE;
    }
    else if (*pending_redirect == REDIRECT_ERROR)
    {
        command->error_file = token;
        *pending_redirect = REDIRECT_NONE;
    }
    else if (strcmp(token, "<") == 0)
    {
        *pending_redirect = REDIRECT_INPUT;
    }
    else if (strcmp(token, ">") == 0)
    {
        *pending_redirect = REDIRECT_OUTPUT;
    }
    else if (strcmp(token, "2>") == 0)
    {
        *pending_redirect = REDIRECT_ERROR;
    }
    else if (strcmp(token, "&") == 0)
    {
        command->suffix = '&';
    }
    else
    {
        add_argument(command, token);
    }
}

/* check missing redirection file */
void check_redirect_error(enum RedirectState pending_redirect)
{
    if (pending_redirect == REDIRECT_INPUT)
    {
        fprintf(stderr, "missing input file\n");
    }
    else if (pending_redirect == REDIRECT_OUTPUT)
    {
        fprintf(stderr, "missing output file\n");
    }
    else if (pending_redirect == REDIRECT_ERROR)
    {
        fprintf(stderr, "missing error file\n");
    }
}

/* convert the input line into a command structure */
void parse_command(char line[], struct Command *command)
{
    init_command(command);

    char *read = line;
    char *write = line;
    enum RedirectState pending_redirect = REDIRECT_NONE;

    while (*read != '\0')
    {
        while (is_whitespace(*read))
        {
            read++;
        }

        if (*read == '\0')
        {
            break;
        }

        char *token_start = write;
        char quote = '\0';
        int escaped = 0;

        while (*read != '\0')
        {
            char c = *read;

            if (escaped)
            {
                *write++ = c;
                escaped = 0;
                read++;
                continue;
            }

            if (c == '\\')
            {
                escaped = 1;
                read++;
                continue;
            }

            if (quote != '\0')
            {
                if (c == quote)
                {
                    quote = '\0';
                }
                else
                {
                    *write++ = c;
                }

                read++;
                continue;
            }

            if (c == '"' || c == '\'')
            {
                quote = c;
                read++;
                continue;
            }

            if (is_whitespace(c))
            {
                break;
            }

            if (write == token_start && c == '2' && *(read + 1) == '>')
            {
                *write++ = '2';
                *write++ = '>';
                read += 2;
                break;
            }

            if (write == token_start && (c == '<' || c == '>' || c == '&'))
            {
                *write++ = c;
                read++;
                break;
            }

            if (c == '<' || c == '>' || c == '&')
            {
                break;
            }

            *write++ = c;
            read++;
        }

        while (is_whitespace(*read))
        {
            read++;
        }

        *write++ = '\0';

        if (token_start[0] != '\0')
        {
            process_token(command, token_start, &pending_redirect);
        }
    }

    check_redirect_error(pending_redirect);
}

/* parse full input line */
int parse_line(char line[], struct Command commands[])
{
    int command_count = 0;
    char *part_start = line;

    char quote = '\0';
    int escaped = 0;

    for (int i = 0; ; i++)
    {
        char c = line[i];

        if (escaped)
        {
            escaped = 0;
            continue;
        }

        if (c == '\\')
        {
            escaped = 1;
            continue;
        }

        if (quote != '\0')
        {
            if (c == quote)
            {
                quote = '\0';
            }

            continue;
        }

        if (c == '"' || c == '\'')
        {
            quote = c;
            continue;
        }

        if (c == '|' || c == '&' || c == ';' || c == '\0')
        {
            char separator = c;
            line[i] = '\0';

            while (is_whitespace(*part_start))
            {
                part_start++;
            }

            if (*part_start != '\0' && command_count < MAX_COMMANDS)
            {
                parse_command(part_start, &commands[command_count]);

                if (commands[command_count].command != NULL)
                {
                    if (separator == '|')
                    {
                        commands[command_count].suffix = '|';
                    }
                    else if (separator == '&')
                    {
                        commands[command_count].suffix = '&';
                    }

                    command_count++;
                }
            }

            if (separator == '\0')
            {
                break;
            }

            part_start = &line[i + 1];
        }
    }

    return command_count;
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
        current_prompt = prompt;
    }
    else
    {
        printf("usage: prompt name\n");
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

/* recall command at index */
int recall_history(char history[][MAX_LINE], int index, char line[])
{
    if (index < 0)
    {
        printf("no commands in history\n");
        return 0;
    }

    strcpy(line, history[index]);
    printf("%s\n", line);

    return 1;
}

/* recall last command */
int recall_last_command(char history[][MAX_LINE], int history_count, char line[])
{
    if (history_count == 0)
    {
        printf("no commands in history\n");
        return 0;
    }

    return recall_history(history, history_count - 1, line);
}

/* recall command by number */
int recall_number_command(char history[][MAX_LINE], int history_count, char line[])
{
    int number = atoi(line + 1);
    int index = number - 1;

    if (number <= 0 || index >= history_count)
    {
        printf("no such command in history\n");
        return 0;
    }

    return recall_history(history, index, line);
}

/* recall command by prefix */
int recall_prefix_command(char history[][MAX_LINE], int history_count, char line[])
{
    char *prefix = line + 1;

    for (int i = history_count - 1; i >= 0; i--)
    {
        if (strncmp(history[i], prefix, strlen(prefix)) == 0)
        {
            return recall_history(history, i, line);
        }
    }

    printf("no matching command found\n");
    return 0;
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
            foreground_running = 1;
            waitpid(pid, NULL, 0);
            foreground_running = 0;
        }
    }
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
    int background = commands[end].suffix == '&';

    int pipe_fd[MAX_COMMANDS - 1][2];
    pid_t pids[MAX_COMMANDS];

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
        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");
            return;
        }

        if (pid == 0)
        {
            if (i > 0)
            {
                dup2(pipe_fd[i - 1][0], STDIN_FILENO);
            }

            if (i < total_commands - 1)
            {
                dup2(pipe_fd[i][1], STDOUT_FILENO);
            }

            for (int j = 0; j < total_commands - 1; j++)
            {
                close(pipe_fd[j][0]);
                close(pipe_fd[j][1]);
            }

            redirect_streams(&commands[start + i]);
            expand_wildcards(&commands[start + i]);

            execvp(commands[start + i].command, commands[start + i].args);
            perror("execvp");
            exit(EXIT_FAILURE);
        }

        pids[i] = pid;
    }

    for (int i = 0; i < total_commands - 1; i++)
    {
        close(pipe_fd[i][0]);
        close(pipe_fd[i][1]);
    }

    if (background)
    {
        printf("[background pid %d]\n", pids[total_commands - 1]);
    }
    else
    {
        for (int i = 0; i < total_commands; i++)
        {
            waitpid(pids[i], NULL, 0);
        }
        
        foreground_running = 0;
    }
}

/* run parsed commands */
void execute_commands(struct Command commands[],
                      int command_count,
                      char prompt[],
                      char history[][MAX_LINE],
                      int history_count)
{
    for (int i = 0; i < command_count; i++)
    {
        if (commands[i].suffix == '|' &&
            i + 1 < command_count)
        {
            int end = i;

            while (end < command_count - 1 &&
                   commands[end].suffix == '|')
            {
                end++;
            }

            /* flush shell output before creating pipeline processes */
            fflush(stdout);
            fflush(stderr);

            execute_pipeline(commands, i, command_count);

            i = end;
            continue;
        }

        if (run_builtin(&commands[i],
                        prompt,
                        history,
                        history_count))
        {
            /* send built-in output before running the next command */
            fflush(stdout);
            fflush(stderr);
            continue;
        }

        /* flush any pending shell output before fork and exec */
        fflush(stdout);
        fflush(stderr);

        execute_command(&commands[i]);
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

/* ignore terminal signals */
void ignore_signal(int signal)
{
    (void)signal;

    if (foreground_running)
    {
        printf("\n");
        fflush(stdout);
        return;
    }

    printf("\n%s> ", current_prompt);
    fflush(stdout);
}

/* read one line from the terminal */
int read_line(char line[], int size, char prompt[], char history[][MAX_LINE], int history_count)
{
    struct termios old_term;
    struct termios new_term;

    int terminal_changed = 0;

    /*
     * when the shell runs locally: stdin is a terminal and termios
     * can be used for character-by-character input and arrow keys.
     *
     * when the shell runs through Part B: stdin is a TCP socket,
     * so termios must not be applied.
     */
    if (isatty(STDIN_FILENO))
    {
        if (tcgetattr(STDIN_FILENO, &old_term) == -1)
        {
            perror("tcgetattr");
            return 0;
        }

        new_term = old_term;
        new_term.c_lflag &= ~(ICANON | ECHO);

        if (tcsetattr(STDIN_FILENO, TCSANOW, &new_term) == -1)
        {
            perror("tcsetattr");
            return 0;
        }

        terminal_changed = 1;
    }

    printf("%s> ", prompt);
    fflush(stdout);

    int index = 0;
    int ch;
    int history_index = history_count;

    while ((ch = getchar()) != '\n' && ch != EOF)
    {
        /* detect arrow keys */
        if (ch == 27)
        {
            int ch1 = getchar();
            int ch2 = getchar();

            if (ch1 == '[')
            {
                if (ch2 == 'A')
                {
                    if (history_count > 0 && history_index > 0)
                    {
                        history_index--;

                        strcpy(line, history[history_index]);
                        index = strlen(line);

                        printf("\r\033[K%s> %s", prompt, line);
                        fflush(stdout);
                    }
                }
                else if (ch2 == 'B')
                {
                    if (history_index < history_count - 1)
                    {
                        history_index++;

                        strcpy(line, history[history_index]);
                        index = strlen(line);

                        printf("\r\033[K%s> %s", prompt, line);
                        fflush(stdout);
                    }
                    else
                    {
                        history_index = history_count;
                        index = 0;
                        line[0] = '\0';

                        printf("\r\033[K%s> ", prompt);
                        fflush(stdout);
                    }
                }
            }

            continue;
        }

        /* backspace or delete */
        if (ch == 127 || ch == 8)
        {
            if (index > 0)
            {
                index--;
                line[index] = '\0';

                printf("\b \b");
                fflush(stdout);
            }

            continue;
        }

        if (index < size - 1)
        {
            line[index++] = ch;
            putchar(ch);
            fflush(stdout);
        }
    }

    line[index] = '\0';

    printf("\n");
    fflush(stdout);

    /*
     * only restore terminal settings if they were successfully changed
     * in remote mode, stdin is a socket and no terminal settings exist
     */
    if (terminal_changed)
    {
        if (tcsetattr(STDIN_FILENO, TCSANOW, &old_term) == -1)
        {
            perror("tcsetattr restore");
        }
    }

    return ch != EOF;
}

/* main shell loop */
int main(void)
{
    char line[MAX_LINE];
    char prompt[MAX_PROMPT] = "%";
    struct Command commands[MAX_COMMANDS];

    current_prompt = prompt;
    
    char history[MAX_HISTORY][MAX_LINE];
    int history_count = 0;

    struct sigaction act;

    /* SIGCHLD */
    sigemptyset(&act.sa_mask);
    act.sa_flags = SA_NOCLDSTOP | SA_RESTART;
    act.sa_handler = handle_sigchld;
    sigaction(SIGCHLD, &act, NULL);

    /* SIGINT */
    sigemptyset(&act.sa_mask);
    act.sa_flags = SA_RESTART;
    act.sa_handler = ignore_signal;
    sigaction(SIGINT, &act, NULL);

    /* SIGQUIT */
    sigemptyset(&act.sa_mask);
    act.sa_flags = SA_RESTART;
    act.sa_handler = ignore_signal;
    sigaction(SIGQUIT, &act, NULL);

    /* SIGTSTP */
    sigemptyset(&act.sa_mask);
    act.sa_flags = SA_RESTART;
    act.sa_handler = ignore_signal;
    sigaction(SIGTSTP, &act, NULL);

    while (1)
    {
        if (!read_line(line, sizeof(line), prompt, history, history_count))
        {
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        if (strcmp(line, "!!") == 0)
        {
            if (!recall_last_command(history, history_count, line))
            {
                continue;
            }
        }

        if (line[0] == '!' && strcmp(line, "!!") != 0)
        {
            if (line[1] >= '0' && line[1] <= '9')
            {
                if (!recall_number_command(history, history_count, line))
                {
                    continue;
                }
            }
            else
            {
                if (!recall_prefix_command(history, history_count, line))
                {
                    continue;
                }
            }
        }

        add_history(history, &history_count, line);

        int command_count = parse_line(line, commands);

        execute_commands(commands, command_count, prompt, history, history_count);
    }

    return 0;
}
