#include "scheme-private.h"

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static pointer usage_error(scheme *interpreter, const char *message)
{
    fprintf(stderr, "quartz: %s\n", message);
    return mk_integer(interpreter, 2);
}

static int text_argument(pointer value)
{
    return is_string(value) &&
           (size_t)value->_object._string._length == strlen(string_value(value));
}

static pointer run_command_with_prefix(scheme *interpreter, pointer arguments,
                                       const char *program, const char *action)
{
    int count = list_length(interpreter, arguments);
    int prefix = program ? (action ? 2 : 1) : 0;
    if (count < 0 || count + prefix < 1)
        return usage_error(interpreter, "expected (run \"program\" \"argument\" ...)");

    char **argv = calloc((size_t)count + prefix + 1, sizeof(*argv));
    if (!argv) {
        perror("quartz: allocate arguments");
        return mk_integer(interpreter, 125);
    }
    if (program)
        argv[0] = (char *)program;
    if (action)
        argv[1] = (char *)action;
    for (int i = prefix; i < count + prefix; ++i, arguments = pair_cdr(arguments)) {
        pointer value = pair_car(arguments);
        if (!text_argument(value)) {
            free(argv);
            return usage_error(interpreter, "command arguments must be strings without NUL bytes");
        }
        argv[i] = string_value(value);
    }

    /* Pass arguments directly. Scheme strings are never expanded by a shell. */
    pid_t child = fork();
    if (child == 0) {
        signal(SIGINT, SIG_DFL);
        execvp(argv[0], argv);
        int status = errno == ENOENT ? 127 : 126;
        perror(argv[0]);
        _exit(status);
    }
    free(argv);
    if (child < 0) {
        perror("quartz: fork");
        return mk_integer(interpreter, 125);
    }

    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        perror("quartz: wait");
        return mk_integer(interpreter, 125);
    }
    return mk_integer(interpreter, WIFEXITED(status) ? WEXITSTATUS(status) :
                       128 + WTERMSIG(status));
}

static pointer run_command(scheme *interpreter, pointer arguments)
{
    return run_command_with_prefix(interpreter, arguments, NULL, NULL);
}

static pointer gem_command(scheme *interpreter, pointer arguments)
{
    return run_command_with_prefix(interpreter, arguments, "gem", NULL);
}

static pointer install_gem(scheme *interpreter, pointer arguments)
{
    return run_command_with_prefix(interpreter, arguments, "gem", "install");
}

static pointer remove_gem(scheme *interpreter, pointer arguments)
{
    return run_command_with_prefix(interpreter, arguments, "gem", "remove");
}

static pointer change_directory(scheme *interpreter, pointer arguments)
{
    if (list_length(interpreter, arguments) != 1 || !text_argument(pair_car(arguments)))
        return usage_error(interpreter, "expected (cd \"directory\")");
    const char *path = string_value(pair_car(arguments));
    if (chdir(path) == 0)
        return mk_integer(interpreter, 0);
    perror(path);
    return mk_integer(interpreter, 1);
}

int main(int argc, char **argv)
{
    FILE *input = stdin;
    const char *expression = NULL;
    if (argc == 3 && strcmp(argv[1], "-c") == 0) {
        expression = argv[2];
    } else if (argc == 2 && strcmp(argv[1], "-") != 0 && argv[1][0] != '-') {
        input = fopen(argv[1], "r");
        if (!input) {
            perror(argv[1]);
            return 1;
        }
    } else if (argc > 1 && (argc != 2 || strcmp(argv[1], "-") != 0)) {
        fputs("usage: quartz [-c FORM | FILE | -]\n", stderr);
        return argc == 2 && strcmp(argv[1], "--help") == 0 ? 0 : 2;
    }

    scheme *interpreter = calloc(1, sizeof(*interpreter));
    if (!interpreter || !scheme_init(interpreter)) {
        free(interpreter);
        if (input != stdin)
            fclose(input);
        return 1;
    }
    scheme_set_input_port_file(interpreter, input);
    scheme_set_output_port_file(interpreter, stdout);
    scheme_registerable commands[] = {
        {run_command, "run"}, {change_directory, "cd"}, {gem_command, "gem"},
        {install_gem, "install"}, {remove_gem, "remove"}
    };
    scheme_register_foreign_func_list(interpreter, commands, 5);

    if (expression) {
        scheme_load_string(interpreter, expression);
    } else {
        if (input == stdin && isatty(STDIN_FILENO)) {
            puts("quartz Scheme shell. Try (run \"ls\") or (install \"console\").");
            signal(SIGINT, SIG_IGN);
        }
        scheme_load_named_file(interpreter, input, input == stdin ? NULL : argv[1]);
    }
    int result = interpreter->retcode;
    scheme_deinit(interpreter);
    free(interpreter);
    if (input != stdin)
        fclose(input);
    return result;
}
