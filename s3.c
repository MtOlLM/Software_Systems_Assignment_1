#include "s3.h"

///Simple for now, but will be expanded in a following section
void construct_shell_prompt(char shell_prompt[], char *lwd)
{
    strcpy(shell_prompt, "[");
    strcat(shell_prompt, lwd);
    strcat(shell_prompt, "]$ ");
}

///Prints a shell prompt and reads input from the user
void read_command_line(char line[], char *lwd)
{
    char shell_prompt[MAX_PROMPT_LEN];
    construct_shell_prompt(shell_prompt, lwd);
    printf("%s", shell_prompt);

    ///See man page of fgets(...)
    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        perror("fgets failed\n");
        exit(1);
    }
    ///Remove newline (enter)
    line[strlen(line) - 1] = '\0';
}

void parse_command(char line[], char *args[], int *argsc)
{
    //Text inside single or double quotes stays as one argument and the quotes are removed
    char *src = line; //character to read
    char *dst = line; //position to write
    *argsc = 0;

    while (*src != '\0' && *argsc < MAX_ARGS - 1)
    {
        while (*src == ' ' || *src == '\t' || *src == '\n') src++;
        if (*src == '\0') break;

        args[(*argsc)] = dst;
        (*argsc)++;
        char quote = '\0'; //the quote character we are inside, or '\0'
        bool has_glob = false; //an unquoted * ? or [
        while (*src != '\0' && (quote != '\0' || (*src != ' ' && *src != '\t' && *src != '\n')))
        {
            if (quote != '\0' && *src == quote) quote = '\0';//close the quote
            else if (quote == '\0' && (*src == '"' || *src == '\'')) quote = *src; //start the quote
            else{
                if (quote == '\0' && (*src == '*' || *src == '?' || *src == '[')) has_glob = true; //quoted characters never glob
                *dst = *src;//normal character
                dst++;
            }
            src++;
        }
        if (*src != '\0') src++; //step over the separator that ended the token
        *dst = '\0';
        dst++;
        if (has_glob) expand_glob(args, argsc); //replace the pattern with the matching names
    }
    args[*argsc] = NULL; ///args must be null terminated
}

//replaces the last argument, a pattern like *.txt, with the file names it matches
//GLOB_NOCHECK keeps the pattern as it is when nothing matches
void expand_glob(char *args[], int *argsc)
{
    glob_t g;
    if (glob(args[*argsc - 1], GLOB_NOCHECK, NULL, &g) != 0) return; //return 0 for successful completion

    (*argsc)--; //the pattern is replaced by the matches
    for (size_t i = 0; i < g.gl_pathc; i++)
    {
        if (*argsc >= MAX_ARGS - 1)
        {
            printf("s3: too many arguments, some matches left out\n");
            break;
        }
        args[(*argsc)++] = g.gl_pathv[i];
    }
}

///Launch related functions
void child(char *args[], int argsc)
{
    ///Implement this function:

    ///Use execvp to load the binary 
    ///of the command specified in args[ARG_PROGNAME].
    ///For reference, see the code in lecture 3.
    execvp(args[ARG_PROGNAME], args);
    //if execvp() successes, the following lines won't be excecuted
    printf("execvp() failed%s\n",args[0]);
    exit(1);
}

bool command_with_redirection(char *args[], int argsc){
    for(int i = 0; i < argsc; i++){
        if(strcmp(">",args[i]) == 0 || strcmp(">>",args[i]) == 0 || strcmp("<",args[i]) == 0) return true;
    }
    return false;
}

void input_redirection(char *args[], int argsc, int idx){
    //making 100% sure
    if(idx >= argsc){
        printf("missing input file name\n");
        exit(1);
    }

    int fd = open(args[idx],O_RDONLY);

    if(fd == -1){
        printf("open input file failed\n");
        exit(1);
    }

    if(dup2(fd, STDIN_FILENO) == -1){
        printf("dup2 input failed\n");
        close(fd);
        exit(1);
    }

    close(fd);

}
void output_redirection(char *args[], int argsc, int idx, bool overwrite){
    //making 100% sure
    if(idx >= argsc){
        printf("missing output file name\n");
        exit(1);
    }

    int fd;
    if(overwrite){
        //O_TRUNC clears the file before writing to it
        fd = open(args[idx], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    }
    else{
        fd = open(args[idx], O_WRONLY | O_CREAT | O_APPEND, 0644);
    }

    if(fd == -1){
        printf("open output file failed\n");
        exit(1);
    }

    if(dup2(fd, STDOUT_FILENO) == -1){
        printf("dup2 output failed\n");
        close(fd);
        exit(1);
    }

    close(fd);
    
}


void child_with_redirection(char *args[], int argsc){
    //+1 for filename testing purpose
    char *clean_args[argsc+1];
    int clean_argsc = 0;

    for(int i = 0; i < argsc; i++){
        //output redirection
        if(strcmp(">",args[i]) == 0 || strcmp(">>",args[i]) == 0){
            if(i + 1 >= argsc){
                printf("missing output file name\n");
                exit(1);
            }
            output_redirection(args, argsc, i+1, strcmp(">",args[i]) == 0);
            i++;
        }
        //input redirection
        else if(strcmp("<",args[i]) == 0){
            if(i + 1 >= argsc){
                printf("missing output file name\n");
                exit(1);
            }
            input_redirection(args, argsc, i+1);
            i++;
        }
        else{
            clean_args[clean_argsc++] = args[i];
        }
    }
    clean_args[clean_argsc] = NULL; ///args must be null terminated

    child(clean_args,clean_argsc);
}

void init_lwd(char *lwd){
    //If return NULL, getcwd() has failed
    if(getcwd(lwd,MAX_PROMPT_LEN-6) == NULL){
        printf("get directory failed\n");
        exit(1);
    }
}

bool is_cd(char *args[], int argsc){
    if (strcmp(args[ARG_PROGNAME],"cd") == 0) return true;
    return false;
}

void run_cd(char *args[],int argsc,char *lwd,char *pwd){
    char cd[MAX_PROMPT_LEN];
    char *arg1 = args[ARG_1];

    if(arg1 == NULL){
        char *home = getenv("HOME");
        strcpy(cd, home == NULL ? "/": home);
    }
    else if(strcmp(arg1,"-") == 0) strcpy(cd, pwd);
    else strcpy(cd, arg1);

    if(chdir(cd) == -1){
        printf("change directory failed\n");
        return;
    }

    strcpy(pwd,lwd);
    init_lwd(lwd);
}

void pipe_redirection(int in_fd, int out_fd, int unused_fd){
    //wire up the pipe ends
    if((in_fd != -1) && (dup2(in_fd, STDIN_FILENO) == -1)){
        printf("dup2 failed\n");
        exit(1);
    }
    if((out_fd != -1) && (dup2(out_fd, STDOUT_FILENO) == -1)){
        printf("dup2 failed\n");
        exit(1);
    }
    //close all original pipe ports
    if(in_fd != -1) close(in_fd);
    if(out_fd != -1) close(out_fd);
    if(unused_fd != -1) close(unused_fd);
}

void single_stage_command(char *args[], int argsc, char *lwd, char *pwd,int in_fd, int out_fd, int unused_fd, int *childcnt){
    if(is_cd(args, argsc)){//cd command
            run_cd(args, argsc, lwd, pwd);
    }
    else if (strcmp("exit",args[ARG_PROGNAME]) == 0) {
        exit(0);
    }
    else{
        int rc = fork();
        if(rc < 0){
            printf("fork failed\n");
            exit(1);
        }
        else if (rc == 0){
            //Child branch
            pipe_redirection(in_fd, out_fd, unused_fd);

            if(command_with_redirection(args, argsc)){
                child_with_redirection(args, argsc);
            }else{
                child(args, argsc);
            }
        }
        else{
            //Parent branch
            (*childcnt)++;
        }
    }
    if (in_fd != -1)  close(in_fd);
    if (out_fd != -1) close(out_fd);
}


void single_command_handler(char *args[], int argsc, char *lwd, char *pwd){
    //current and previous command
    char *cmd[MAX_ARGS];
    int cmdc = 0;
    int pre_read = -1;
    int childcnt = 0;
    for (int i = 0; i <= argsc; i++){
        bool is_last = (i == argsc);
        bool is_pipe = !is_last && (strcmp("|", args[i]) == 0);
        if(!is_last && !is_pipe){
            cmd[cmdc++] = args[i];
            continue;
        }
        
        if(cmdc == 0){
            printf("pipe input/output does not exist\n");
            if(pre_read != -1) close(pre_read);
            break;
        }

        cmd[cmdc] = NULL;

        int fd[2] = {-1, -1};

        if(!is_last){
            if(pipe(fd) < 0){
                printf("pipe creation failed\n");
                exit(1);
            }   
        }

        single_stage_command(cmd, cmdc, lwd, pwd, pre_read, fd[1], fd[0], &childcnt);
        pre_read = fd[0];
        cmdc = 0;
    }

    //reap all child together
    for(int i = 0; i < childcnt; i++){
        reap();
    }
}

//check that every quote is closed and every bracket outside quotes is matched
bool syntax_ok(char line[]){
    char quote = '\0';     //the quote character we are inside
    int depth = 0;
    for(char *c = line; *c != '\0'; c++){
        if(quote != '\0'){
            if(*c == quote) quote = '\0'; //closing quote
        }
        else if(*c == '"' || *c == '\'') quote = *c; //opening quote
        else if(*c == '(') depth++;
        else if(*c == ')' && --depth < 0){
            printf("s3: unmatched parenthesis\n");
            return false;
        }
    }
    if(quote != '\0'){
        printf("s3: missing closing quote\n");
        return false;
    }
    if(depth != 0){
        printf("s3: unmatched parenthesis\n");
        return false;
    }
    return true;
}

bool is_subshell(char line[]){
    //a '(' that is not inside quotes
    return find_top_level(line, '(') != NULL;
}

//returns the first separation character that is outside brackets and quotes, or NULL
char *find_top_level(char *s, char separation){
    int depth = 0;
    char quote = '\0';
    for(char *c = s; *c != '\0'; c++){
        if(quote != '\0'){
            if(*c == quote) quote = '\0'; //end of quoted text
        }
        else if(*c == '"' || *c == '\'') quote = *c; //start of quoted text
        else if(*c == separation && depth == 0) return c;
        else if(*c == '(') depth++;
        else if(*c == ')') depth--;
    }
    return NULL;
}

//Skips leading spaces and tabs
char *skip_spaces(char *s){
    while(*s == ' ' || *s == '\t') s++;
    return s;
}

void subshell_stage(char *stage, char *lwd, char *pwd, int in_fd, int out_fd, int unused_fd, int *childcnt){
    char *inner = stage + 1; // skip the '('
    char *end = find_top_level(inner, ')'); //the matching ')', brackets are already balanced
    *end = '\0';

    char *args[MAX_ARGS];
    int argsc;
    // get the subshell redirection
    parse_command(end + 1, args, &argsc);

    int rc = fork();
    if(rc < 0){
        printf("fork failed\n");
        exit(1);
    }
    else if(rc == 0){
        //child branch: connect the pipe ends, then any redirections after the ')'
        pipe_redirection(in_fd, out_fd, unused_fd);
        for(int i = 0; i < argsc; i++){
            if(strcmp(">", args[i]) == 0 || strcmp(">>", args[i]) == 0){
                output_redirection(args, argsc, i+1, strcmp(">", args[i]) == 0);
                i++;
            }
            else if(strcmp("<", args[i]) == 0){
                input_redirection(args, argsc, i+1);
                i++;
            }
            else{
                printf("s3: unexpected %s after subshell\n", args[i]);
                exit(1);
            }
        }
        shell_handler(inner, lwd, pwd);
        //child branch stops here
        exit(0);
    }
    else{
        //Parent branch
        (*childcnt)++;
    }
    if (in_fd != -1)  close(in_fd);
    if (out_fd != -1) close(out_fd);
}

//runs one pipeline: stages separated by '|', each a command or a subshell, including just one single command
void pipeline_handler(char line[], char *lwd, char *pwd){
    char *args[MAX_ARGS];
    int argsc;

    //no brackets: the original path, which keeps cd and exit in this process
    if(!is_subshell(line)){
        parse_command(line, args, &argsc);
        if(argsc != 0) single_command_handler(args, argsc, lwd, pwd);
        return;
    }

    //cut the line into stages at each '|' that is not inside brackets
    char *stages[MAX_ARGS];
    int stagec = 0;
    char *s = line;
    while(stagec < MAX_ARGS){
        char *bar = find_top_level(s, '|');
        stages[stagec++] = s;
        if(bar == NULL) break;
        *bar = '\0';
        s = bar + 1;
    }

    int pre_read = -1;
    int childcnt = 0;
    for(int i = 0; i < stagec; i++){
        bool is_last;
        is_last = (i == stagec - 1);
        int fd[2] = {-1, -1};
        if(!is_last){
            if(pipe(fd) < 0){
                printf("pipe creation failed\n");
                exit(1);
            }
        }
        char *stage = skip_spaces(stages[i]);
        // a piped subshell must start with '('
        // input/output redirection of the whole subshell must be attached at the end
        if(*stage == '('){
            subshell_stage(stage, lwd, pwd, pre_read, fd[1], fd[0], &childcnt);
        }
        else{
            if(!is_subshell(stage)) parse_command(stage, args, &argsc);
            //invalid subshell or an empty stage
            if(is_subshell(stage) || argsc == 0){
                printf("s3: syntax error in pipe\n");
                if(pre_read != -1) close(pre_read);
                if(fd[0] != -1) close(fd[0]);
                if(fd[1] != -1) close(fd[1]);
                break;
            }
            single_stage_command(args, argsc, lwd, pwd, pre_read, fd[1], fd[0], &childcnt);
        }
        pre_read = fd[0];
    }

    //reap all children together
    for(int i = 0; i < childcnt; i++){
        reap();
    }
}

void shell_handler(char line[], char *lwd, char *pwd){
    //refuse the whole line if a quote or bracket is left open
    if(!syntax_ok(line)) return;
    //run each ';' separated top-level part in order
    char *s = line;
    while(true){
        char *semi = find_top_level(s, ';');
        if(semi != NULL) *semi = '\0';
        pipeline_handler(s, lwd, pwd);
        if(semi == NULL) break;
        s = semi + 1;
    }
}

