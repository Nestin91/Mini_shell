/*
Name: Nestin Gregorios Sunny
Date: 17.12.2025

Description:
Minishell Project

Sample Input:
./a.out

Sample Output:
mini_shell$ echo $$
1036
mini_shell$ $?
mini_shell$ echo $?
0
mini_shell$ echo $SHELL
/bin/bash
mini_shell$ ls  
a.out  cmd.c  external_cmd.txt  king  main.c  main.h
*/

#include"main.h"

int pid;
int status;

/* Initialize header to NULL*/
Slist *head = NULL;
char *external_cmd[153];
extern char prompt_string[20];
extern char input_string[50];

void signal_handler(int sig_num)
{
    if (sig_num == SIGINT)
    {
        if(pid == 0)
        {
            printf(ANSI_COLOR_GREEN "\n%s ", prompt_string);
            printf(ANSI_COLOR_RESET);
        }
        fflush(stdout);
    }
    else if (sig_num == SIGTSTP)
    {
        if (pid != 0)
        {
            insert_at_first(&head, pid, input_string);
        }
        else
        {
            printf(ANSI_COLOR_GREEN "\n%s ", prompt_string);
            printf(ANSI_COLOR_RESET);
        }
        fflush(stdout);
    }

    if (sig_num == SIGCHLD)
    {
        while(waitpid(-1, &status, WNOHANG) > 0);
    }
}

void scan_input(char *prompt, char *input_string)
{

    /* Register the SIGINT, SIGTSPT and SIGCHLD with signal_handler */
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    signal(SIGCHLD, signal_handler);

    extract_external_commands();
    system("clear");
    while (1)
    {
        //bzero(input_string, 0);
        memset(input_string, 0, 50);
        
        /* Print prompt string */
        printf(ANSI_COLOR_GREEN "%s ",prompt);
        printf(ANSI_COLOR_RESET);
        fflush(stdout);

        /* Scan input from user */
        scanf("%[^\n]", input_string);
        __fpurge(stdin);

        /* Check input string is empty */
        if (input_string[0] == '\0')
        {
            continue;
        }
        
        /* Check input string is enviroment variable(PS1=) */
        if (strncmp(input_string, "PS1", 3) == 0) 
        {
            /* Case 1: Next character must be '=' (no space allowed) */
            if (input_string[3] != '=') 
            {
                // invalid (space or other char before '=')
                printf(ANSI_COLOR_RED "Error: There should not be any space or any character before '='\n");
                printf("Usage: PS1=<NEW_PROMPT>\n");
                printf(ANSI_COLOR_RESET);
            }
            /* Case 2: "PS1=" → empty prompt → don't update */
            else if (input_string[4] == '\0') 
            {
                // invalid → do nothing
                printf(ANSI_COLOR_RED "No Command: %d\n", NO_COMMAND);
                printf("Usage: PS1=<NEW_PROMPT>\n");
                printf(ANSI_COLOR_RESET);
            }
            /* Case 3: check that immediately after '=' there is NO SPACE */
            else if (input_string[4] == ' ') 
            {
                // invalid → do nothing
                printf(ANSI_COLOR_RED "Error: There should not be any space after '='\n");
                printf("Usage: PS1=<NEW_PROMPT>\n");
                printf(ANSI_COLOR_RESET);
            }
            /* Case 4: check NO SPACE before '=' → already enforced since strncmp checks exact "PS1=" */
            else 
            {
                /* Valid → update prompt */
                strcpy(prompt, input_string + 4);
            }
        }

        /* Extract command */
        char *cmd = get_command(input_string);
        
        /* Check what is type of command [Builtin/ External/ No_Command]*/
        int ret = check_command_type(cmd);

        /* Based on return value execute corresponding commands*/
        if (ret == BUILTIN)
        {
            execute_internal_commands(input_string);
        }
        else if (ret == EXTERNAL)
        {
            /* Create a process */
            pid = fork();
            if (pid == -1)
            {
                perror("fork");
                exit(1);
            }

            if (pid == 0)
            {
                /* Child Process */
                //pid = getpid();
                signal(SIGINT, SIG_DFL);
                signal(SIGTSTP, SIG_DFL);
                execute_external_commands(input_string);
            }
            else if (pid > 0)
            {
                /* Parent should wait until the child state change */
                
                waitpid(pid, &status, WUNTRACED);
                pid = 0;
            }
        }

        /* Check input_string is fd, bg or jobs*/
        if (strncmp(input_string, "jobs", 4) == 0)
        {
            /* Print list */
            print_list(head);
        }
        else if (strncmp(input_string,"fg", 2) == 0)
        {
            if (head == NULL) 
            {
                printf(ANSI_COLOR_RED "bash: fg: current: no such job\n");
                printf(ANSI_COLOR_RESET);
            } 
            else 
            {
                kill(head->pid, SIGCONT);
                waitpid(head->pid, &status, WUNTRACED);
                printf(ANSI_COLOR_CYAN "%s\n", head->cmd);
                printf(ANSI_COLOR_RESET);
                delete_first(&head);
            }

        }
        else if (strncmp(input_string, "bg", 2) == 0)
        {
            if (head == NULL) 
            {
                printf(ANSI_COLOR_RED "bash: bg: current: no such job\n");
                printf(ANSI_COLOR_RESET);
            } 
            else 
            {
                kill(head->pid, SIGCONT);
                printf(ANSI_COLOR_BLUE "%s &\n", head->cmd);
                printf(ANSI_COLOR_RESET);
            }
        }
        
        /* Check for echo */
        if (strncmp(input_string, "echo", 4) == 0)
        {
            echo(input_string, status);
        }
        
        free(cmd);
    }
}

char *get_command(char *input_string)
{
    /* Find first space in the input */
    char *space_ptr = strchr(input_string, ' ');

    int len;
    if (space_ptr != NULL)
    {
        len = space_ptr - input_string;   // distance to space
    }    
    else
    {
        len = strlen(input_string);       // no space → whole string
    }

    /* Declare a cmd string and allocate memory */
    char *cmd = malloc(len + 1);
    if (cmd == NULL)
    {
        perror("malloc");
        return NULL;
    }

    /* Check the input string char by char and store to cmd */
    strncpy(cmd, input_string, len);

    /* Store NULL at the end */
    cmd[len] = '\0';

    //printf("command : %s\n", cmd);
    return cmd;
}

int check_command_type(char *command)
{
    /* Declare 2d array for builtin command */
    //List of builtin commands
	char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
						"set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
						"exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help", NULL};
    int i;

    /* Check the cmd is Builtin until NULL address */
    for (i = 0; builtins[i] != NULL; i++)
    {
        if (strcmp(command, builtins[i]) == 0)
        {
            return BUILTIN;
        }
    }
    
    /* Check cmd is External */
    for (i = 0; external_cmd[i] != NULL; i++)
    {
        if (strcmp(command, external_cmd[i]) == 0)
        {
            return EXTERNAL;
        }
    }
    
    /* Not builtin, not external */
    return NO_COMMAND;
}

void extract_external_commands()
{

    /* Open file in read only mode*/
    int fd = open("external_cmd.txt", O_RDONLY);
    if (fd == -1)
    {
        external_cmd[0] = NULL;
        perror("open");
        exit(1);
    }

    char buffer[30];
    char ch;

    for (int i = 0; i < 152; i++)
    {
        int j = 0;
        while (read(fd, &ch, 1) > 0 && ch != '\n')
        {
            buffer[j++] = ch;
        }

        buffer[j] = '\0';
        external_cmd[i] = (char *)malloc(strlen(buffer) + 1);
        strcpy(external_cmd[i], buffer);
    }

    external_cmd[152] = NULL;
    close(fd);
}

void execute_internal_commands(char *input_string)
{
    /*Check input string is "exit" */
    if (strcmp(input_string, "exit") == 0)
    {
        exit(0);
    }
    /*Check input string is "pwd" */
    else if (strcmp(input_string, "pwd") == 0)
    {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) != NULL)
        {
            printf(ANSI_COLOR_MAGENTA "%s\n", cwd);
            printf(ANSI_COLOR_RESET);
        }
        else
        {
            perror("pwd");
        }
    }
    /*Check input string is "cd" */
    else if (strncmp(input_string, "cd", 2) == 0)
    {
        char *path = input_string + 3;

        /* If no arguements go to home */
        if (path[0] == '\0')
        {
            path = getenv("HOME");
        }

        chdir(path);
    }
}

void execute_external_commands(char *input_string)
{
    /* Convert the 1d array into 2d array*/
    char cmd[153];
    
    /* Copy input string to cmd */
    strcpy(cmd, input_string);

    /* Get word by word from cmd string and Store it into a 2d array *argv[] */
    int argc = 0;
    char *argv[153];
    char *token = strtok(cmd, " ");
    while (token != NULL)
    {
        argv[argc++] = token;
        token = strtok(NULL, " ");
    }
    argv[argc] = NULL;      //execvp require NULL terminated array

    /* Take the count of the pipes in 2d array */
    int i, count = 0;
    for (i = 0; argv[i] != NULL; i++)
    {
        if (strcmp(argv[i], "|") == 0)
        {
            count++;
        }
    }
    

    if (count == 0)
    {
        execvp(argv[0], argv);
        perror("execvp");
        exit(1);
    }
    else
    {
        /* Implement n pipe */
        int cmd_count = 1;
        int cmd_pos[argc];
        cmd_pos[0] = 0;

        for (i = 0; i < argc; i++)
        {
            if (strcmp(argv[i], "|") == 0)
            {
                argv[i] = NULL;
                cmd_pos[cmd_count++] = i + 1;
            }
        }

        int prev_fd = -1;
        for (i = 0; i < cmd_count; i++)
        {
            int pipe_fd[2];
            if (i < cmd_count - 1)
            {
                if(pipe(pipe_fd) == -1)
                {
                    perror("pipe");
                    exit(1);
                }
            }

            int ret = fork();
            if (ret == -1)
            {
                perror("fork");
                exit(1);
            }

            if (ret == 0)
            {
                /* child */
                if (prev_fd != -1) 
                {
                    dup2(prev_fd, 0);   // connect stdin to previous pipe
                    close(prev_fd);
                }
                if (i < cmd_count - 1) 
                {
                    close(pipe_fd[0]);
                    dup2(pipe_fd[1], 1); // connect stdout to next pipe
                    close(pipe_fd[1]);
                }
                execvp(argv[cmd_pos[i]], argv + cmd_pos[i]);
                perror("execvp");
                exit(1);
            }
            else if (ret > 0)
            {
                /* parent */
                if (prev_fd != -1) 
                {
                    close(prev_fd);
                }
                if (i < cmd_count - 1) 
                {
                    close(pipe_fd[1]);
                    prev_fd = pipe_fd[0]; // save read end for next command
                }
                while (wait(NULL) > 0);
            }
        }
        
    }
}

int insert_at_first(Slist **head, int pid, char *input_string)
{
    /* Create a node */
    Slist *new = malloc(sizeof(Slist));

    /* Validate */
    if (new == NULL)
    {
        perror("malloc");
        return -1;
    }

    /* Update */
    new -> pid = pid;
    strcpy(new -> cmd, input_string);
    new -> link = *head;

    *head = new;

    return 0;
}

int delete_first(Slist **head)
{
    if (*head == NULL)
    {
        printf("Error: List is empty\n");
        return -1;
    }

    Slist *temp = *head;
    *head = temp -> link;

    free(temp);

    return 0;
}

void print_list(Slist *head)
{
    if (head == NULL)
    {
        /* Do nothing */
    }
    else
    {
        while (head)
        {
            printf(ANSI_COLOR_YELLOW "Stopped     %s\n", head -> cmd);
            printf(ANSI_COLOR_RESET);
            head = head->link;
        }
    }
}

void echo(char *input_string, int status)
{
    if (strncmp(input_string + 5 , "$$", 2) == 0)
    {
        printf(ANSI_COLOR_PURPLE "%d\n", getpid());
        printf(ANSI_COLOR_RESET);
    }
    if (strncmp(input_string + 5 , "$?", 2) == 0)
    {
        printf(ANSI_COLOR_PURPLE "%d\n", WEXITSTATUS(status));
        printf(ANSI_COLOR_RESET);
    }
    if (strncmp(input_string + 5 , "$SHELL", 6) == 0)
    {
        printf(ANSI_COLOR_PURPLE "%s\n", getenv("SHELL"));
        printf(ANSI_COLOR_RESET);
    }
}