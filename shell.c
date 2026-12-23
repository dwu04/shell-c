#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define SH_READ_BUFSIZE 1024
#define SH_LINE_TOK_BUFSIZE 64
#define SH_LINE_DELIM " \t\r\n\a"

char *sh_loop_read(void) {
  int bufsize = SH_READ_BUFSIZE;
  int position = 0;
  int c;

  char *buffer = malloc(bufsize * sizeof(char));
  if (buffer == NULL) {
    fprintf(stderr, "loop_read: malloc for buffer failed\n");
    exit(EXIT_FAILURE);
  }

  for (;;) {
    c = getchar();

    if (c == EOF || c == '\n') {
      *(buffer + position) = '\0';
      break;
    } else {
      *(buffer + position) = c;
      position++;
    }

    if (position >= bufsize) {
      bufsize += SH_READ_BUFSIZE;

      char *tmp_buffer = realloc(buffer, bufsize * sizeof(char));
      if (tmp_buffer == NULL) {
        fprintf(stderr, "loop_read: realloc for buffer failed\n");
        exit(EXIT_FAILURE);
      }

      buffer = tmp_buffer;
    }
  }

  if (bufsize > position + 1) {
    bufsize = position + 1;

    char *tmp_buffer = realloc(buffer, bufsize * sizeof(char));
    if (tmp_buffer == NULL) {
      fprintf(stderr, "loop_read: realloc for buffer failed\n");
      exit(EXIT_FAILURE);
    }

    buffer = tmp_buffer;
  }

  return buffer;
}

char **sh_loop_parse(char *line) {
  int bufsize = SH_LINE_TOK_BUFSIZE;
  int position = 0;
  char *token;

  char **tokens = malloc(bufsize * sizeof(char *));
  if (tokens == NULL) {
    fprintf(stderr, "sh_loop_parse: malloc failed\n");
    exit(EXIT_FAILURE);
  }

  token = strtok(line, SH_LINE_DELIM);
  while (token != NULL) {
    *(tokens + position) = token;
    position++;

    if (position >= bufsize) {
      bufsize += SH_LINE_TOK_BUFSIZE;

      char **tmp_tokens = realloc(tokens, bufsize * sizeof(char *));
      if (tmp_tokens == NULL) {
        fprintf(stderr, "sh_loop_parse: realloc failed\n");
        exit(EXIT_FAILURE);
      }

      tokens = tmp_tokens;
    }

    token = strtok(NULL, SH_LINE_DELIM);
  }

  *(tokens + position) = NULL;

  if (bufsize > position + 1) {
    bufsize = position + 1;

    char **tmp_tokens = realloc(tokens, bufsize * sizeof(char *));
    if (tmp_tokens == NULL) {
      fprintf(stderr, "sh_loop_parse: realloc failed\n");
      exit(EXIT_FAILURE);
    }

    tokens = tmp_tokens;
  }

  return tokens;
}

int sh_cd(char **args);
int sh_help(char **args);
int sh_exit(char **args);

char *builtin_str[] = {"cd", "help", "exit"};

int (*builtin_functions[])(char **) = {&sh_cd, &sh_help, &sh_exit};

int num_builtins(void) { return sizeof(builtin_str) / sizeof(char *); }

int sh_cd(char **args) {
  char *dir = *(args + 1);
  if (dir == NULL) {
    fprintf(stderr, "argument expected for sh_cd");
  } else {
    if (chdir(dir) == -1) {
      perror("sh");
    }
  }

  return 1;
}

int sh_launch(char **args) {
  pid_t pid;
  int wstatus;

  pid = fork();
  if (pid == -1) {
    perror("sh");
  } else if (pid == 0) {
    if (execvp(*args, args) == -1) {
      perror("sh");
    }
    exit(EXIT_FAILURE);
  } else {
    do {
      waitpid(pid, &wstatus, WUNTRACED);
    } while (!WIFEXITED(wstatus) && !WIFSIGNALED(wstatus));
  }

  return 1;
}

int sh_loop_exec(char **args) {
  char *arg = *args;
  if (arg == NULL) {
    return 1;
  }

  int i;
  for (i = 0; i < num_builtins(); ++i) {
    if (strcmp(arg, builtin_str[i]) == 0) {
      return builtin_functions[i](args);
    }
  }

  return sh_launch(args);
}

void sh_loop(void) {
  char *line;
  char **args;
  int status;

  do {
    printf(">");

    line = sh_loop_read();
    args = sh_loop_parse(line);
    status = sh_loop_exec(args);

    free(line);
    free(args);
  } while (status);
}

int sh_help(char **args) {
  int i;
  printf("these are the built-in cmds:\n");
  for (i = 0; i < num_builtins(); ++i) {
    printf(" %s\n", *(builtin_str + i));
  }

  return 1;
}

int sh_exit(char **args) { return 0; }

int main(int argc, char **argv) {
  sh_loop();
  return EXIT_SUCCESS;
}
