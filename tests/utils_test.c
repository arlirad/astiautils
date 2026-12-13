#include <astia/utils/args.h>
#include <astia/utils/help.h>
#include <astia/utils/io.h>
#include <astia/utils/line.h>
#include <astia/utils/mode.h>
#include <astia/utils/stack.h>

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failures;

static void expect(int condition, const char* what) {
    if (condition)
        return;

    printf("utils test failed: %s\n", what);
    ++failures;
}

static void expect_text(const char* actual, const char* expected, const char* what) {
    if (actual != NULL && strcmp(actual, expected) == 0)
        return;

    printf("utils test failed: %s\n  got: %s\n  expected: %s\n", what,
           actual != NULL ? actual : "(null)", expected);
    ++failures;
}

/* Capture what FUNCTION writes to FD into BUFFER by running it on a pipe. */
static size_t capture_fd(int fd, int (*function)(void), char* buffer, size_t capacity) {
    int saved = dup(fd);
    int pipe_fds[2];

    if (saved < 0 || pipe(pipe_fds) != 0) {
        if (saved >= 0)
            close(saved);

        return 0;
    }

    dup2(pipe_fds[1], fd);
    close(pipe_fds[1]);

    (void) function();

    close(fd == 1 ? 1 : 2);
    dup2(saved, fd);
    close(saved);

    ssize_t used = read(pipe_fds[0], buffer, capacity - 1);
    close(pipe_fds[0]);

    if (used < 0)
        used = 0;

    buffer[used] = '\0';

    return (size_t) used;
}

static int write_help(void) {
    static const cu_option options[] = {
        {'a', "all", NULL, "do not ignore entries"},
        {'f', "fields", "LIST", "select fields"},
        {0, "help", NULL, "display this help"},
    };

    return cu_help_options("demo", "[OPTION]...", "Demo the option table.", options,
                           sizeof options / sizeof options[0]);
}

static int write_usage(void) {
    return cu_usage("demo", "[-a] FILE");
}

static void help_checks(void) {
    char buffer[1024];

    capture_fd(1, write_help, buffer, sizeof buffer);

    expect_text(buffer,
                "Usage: demo [OPTION]...\n"
                "\n"
                "Demo the option table.\n"
                "\n"
                "  -a, --all          do not ignore entries\n"
                "  -f, --fields=LIST  select fields\n"
                "      --help         display this help\n",
                "help options");

    capture_fd(2, write_usage, buffer, sizeof buffer);

    expect_text(buffer, "usage: demo [-a] FILE\n", "usage");

    expect(cu_usage("demo", "") == 1, "usage status");
    expect(cu_is_help("-h") && cu_is_help("--help"), "help predicate");
    expect(cu_is_version("--version") && !cu_is_version("-V"), "version predicate");
}

static int write_missing_operand(void) {
    return cu_missing_operand("demo");
}

static void mode_checks(void) {
    mode_t mode = 0;
    char   buffer[128];

    expect(cu_parse_mode("644", 0, 0, &mode) == 0 && mode == 0644, "mode octal");
    expect(cu_parse_mode("u=rwx,g=rx,o=", 0777, 1, &mode) == 0 && mode == 0750,
           "mode symbolic");
    expect(cu_parse_mode("z", 0, 0, &mode) != 0, "mode invalid");

    capture_fd(2, write_missing_operand, buffer, sizeof buffer);
    expect_text(buffer,
                "demo: missing operand\nTry 'demo --help' for more information.\n",
                "missing operand message");
}

static void args_checks(void) {
    char* argv[] = {"demo", "first", "--", "-second", "third", NULL};
    cu_args args;

    cu_args_init(&args, 5, argv);

    expect_text(cu_args_next(&args), "first", "operand one");
    expect_text(cu_args_next(&args), "-second", "operand after --");
    expect_text(cu_args_next(&args), "third", "operand three");
    expect(cu_args_next(&args) == NULL, "operands end");

    expect(cu_arg_is("--all", "-a", "--all"), "long match");
    expect(cu_arg_is("-a", "-a", "--all"), "short match");
    expect(!cu_arg_is("-x", "-a", "--all"), "no match");
}

static void permutation_checks(void) {
    static const struct option long_options[] = {
        {"lines", required_argument, NULL, 'n'},
        {"all", no_argument, NULL, 'a'},
        {NULL, 0, NULL, 0},
    };

    char* argv[] = {"demo", "file", "-n", "5", "--all", "other", NULL};

    cu_permute_arguments(6, argv, "n:a", long_options);

    expect_text(argv[1], "-n", "permuted option");
    expect_text(argv[2], "5", "option argument stays with its option");
    expect_text(argv[3], "--all", "second option");
    expect_text(argv[4], "file", "first operand");
    expect_text(argv[5], "other", "second operand");
}

static void line_checks(void) {
    const char* path = "/tmp/astiautils-lines";
    FILE*       file = fopen(path, "w");

    if (file == NULL)
        return;

    fputs("one\ntwo\nlast", file);
    fclose(file);

    int fd = open(path, 0);

    expect(fd >= 0, "line fixture open");

    if (fd < 0)
        return;

    cu_line_reader reader;

    cu_line_reader_init(&reader, fd);

    expect(cu_read_line(&reader) == 1, "line one status");
    expect_text(reader.line, "one\n", "line one");
    expect(cu_read_line(&reader) == 1, "line two status");
    expect_text(reader.line, "two\n", "line two");
    expect(cu_read_line(&reader) == 1, "line three status");
    expect_text(reader.line, "last", "line three");
    expect(cu_read_line(&reader) == 0, "line eof");

    cu_line_reader_destroy(&reader);
    close(fd);
    unlink(path);
}

static void stack_checks(void) {
    cu_stack stack;

    cu_stack_init(&stack, sizeof(int));

    int first = 1, second = 2;

    expect(cu_stack_push(&stack, &first) == 0, "stack push one");
    expect(cu_stack_push(&stack, &second) == 0, "stack push two");
    expect(*(int*) cu_stack_top(&stack) == 2, "stack top");

    cu_stack_pop(&stack);
    expect(*(int*) cu_stack_top(&stack) == 1, "stack top after pop");

    cu_stack_destroy(&stack);
}

static void io_checks(void) {
    int pipe_fds[2];
    char buffer[8] = {0};

    if (pipe(pipe_fds) != 0)
        return;

    expect(cu_write_all(pipe_fds[1], "hello", 5) == 0, "write all");
    close(pipe_fds[1]);
    expect(cu_read_some(pipe_fds[0], buffer, sizeof buffer) == 5, "read some");
    expect_text(buffer, "hello", "pipe contents");
    close(pipe_fds[0]);

    char* joined = cu_child_path("/usr/", "bin");
    expect_text(joined, "/usr/bin", "child path");
    free(joined);
}

int main(void) {
    help_checks();
    mode_checks();
    args_checks();
    permutation_checks();
    line_checks();
    stack_checks();
    io_checks();

    if (failures != 0)
        return 1;

    printf("utils tests ok\n");

    return 0;
}
