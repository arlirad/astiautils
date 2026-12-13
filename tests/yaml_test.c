#include <astia/utils/yaml.h>

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static const char* scalar_of(const struct yaml_value* value) {
    const char* text = yaml_scalar(value);

    return text == NULL ? "<not a scalar>" : text;
}

static void test_flat_mapping(void) {
    const char* text = "listen: /run/dbus/system_bus_socket\n"
                       "max-message: 134217728\n"
                       "max-connections: 128\n";

    struct yaml_document document;

    char error[256] = {0};

    CHECK(yaml_parse(text, strlen(text), &document, error, sizeof error) == 0);

    const struct yaml_value* root = yaml_root(&document);

    CHECK(yaml_type_of(root) == YAML_MAPPING);
    CHECK(strcmp(scalar_of(yaml_mapping_get(root, "listen")),
                 "/run/dbus/system_bus_socket") == 0);
    CHECK(strcmp(scalar_of(yaml_mapping_get(root, "max-message")), "134217728") == 0);
    CHECK(yaml_mapping_get(root, "missing") == NULL);

    yaml_document_free(&document);
}

static void test_nested_mapping(void) {
    const char* text = "limits:\n"
                       "  max_message: 1\n"
                       "  max_connections: 2\n"
                       "listen: /run/bus\n";

    struct yaml_document document;

    char error[256] = {0};

    CHECK(yaml_parse(text, strlen(text), &document, error, sizeof error) == 0);

    const struct yaml_value* root   = yaml_root(&document);
    const struct yaml_value* limits = yaml_mapping_get(root, "limits");

    CHECK(yaml_type_of(limits) == YAML_MAPPING);
    CHECK(strcmp(scalar_of(yaml_mapping_get(limits, "max_message")), "1") == 0);
    CHECK(strcmp(scalar_of(yaml_mapping_get(limits, "max_connections")), "2") == 0);
    CHECK(strcmp(scalar_of(yaml_mapping_get(root, "listen")), "/run/bus") == 0);

    yaml_document_free(&document);
}

static void test_sequence_of_scalars(void) {
    const char* text = "on:\n"
                       "  - kernel\n"
                       "  - path:/mod\n";

    struct yaml_document document;

    char error[256] = {0};

    CHECK(yaml_parse(text, strlen(text), &document, error, sizeof error) == 0);

    const struct yaml_value* on = yaml_mapping_get(yaml_root(&document), "on");

    CHECK(yaml_type_of(on) == YAML_SEQUENCE);
    CHECK(yaml_sequence_count(on) == 2);
    CHECK(strcmp(scalar_of(yaml_sequence_at(on, 0)), "kernel") == 0);
    CHECK(strcmp(scalar_of(yaml_sequence_at(on, 1)), "path:/mod") == 0);
    CHECK(yaml_sequence_at(on, 2) == NULL);

    yaml_document_free(&document);
}

static void test_sequence_of_mappings(void) {
    const char* text = "policy:\n"
                       "  - user: root\n"
                       "    allow: all\n"
                       "  - user: deploy\n"
                       "    names:\n"
                       "      - org.astia.*\n";

    struct yaml_document document;

    char error[256] = {0};

    CHECK(yaml_parse(text, strlen(text), &document, error, sizeof error) == 0);

    const struct yaml_value* policy = yaml_mapping_get(yaml_root(&document), "policy");

    CHECK(yaml_type_of(policy) == YAML_SEQUENCE);
    CHECK(yaml_sequence_count(policy) == 2);

    const struct yaml_value* first = yaml_sequence_at(policy, 0);

    CHECK(yaml_type_of(first) == YAML_MAPPING);
    CHECK(strcmp(scalar_of(yaml_mapping_get(first, "user")), "root") == 0);
    CHECK(strcmp(scalar_of(yaml_mapping_get(first, "allow")), "all") == 0);

    const struct yaml_value* second = yaml_sequence_at(policy, 1);

    CHECK(strcmp(scalar_of(yaml_mapping_get(second, "user")), "deploy") == 0);

    const struct yaml_value* names = yaml_mapping_get(second, "names");

    CHECK(yaml_sequence_count(names) == 1);
    CHECK(strcmp(scalar_of(yaml_sequence_at(names, 0)), "org.astia.*") == 0);

    yaml_document_free(&document);
}

static void test_quotes_comments_and_nulls(void) {
    const char* text = "# leading comment\n"
                       "description: \"Rebuild: the initrd\"   # trailing\n"
                       "command: 'echo hi'\n"
                       "empty:\n"
                       "url: http://example.invalid/x\n";

    struct yaml_document document;

    char error[256] = {0};

    CHECK(yaml_parse(text, strlen(text), &document, error, sizeof error) == 0);

    const struct yaml_value* root = yaml_root(&document);

    CHECK(strcmp(scalar_of(yaml_mapping_get(root, "description")),
                 "Rebuild: the initrd") == 0);
    CHECK(strcmp(scalar_of(yaml_mapping_get(root, "command")), "echo hi") == 0);
    CHECK(yaml_type_of(yaml_mapping_get(root, "empty")) == YAML_NULL);
    CHECK(strcmp(scalar_of(yaml_mapping_get(root, "url")), "http://example.invalid/x") ==
          0);

    yaml_document_free(&document);
}

static void test_document_scalar(void) {
    const char* text = "hello\n";

    struct yaml_document document;

    char error[256] = {0};

    CHECK(yaml_parse(text, strlen(text), &document, error, sizeof error) == 0);
    CHECK(yaml_type_of(yaml_root(&document)) == YAML_SCALAR);
    CHECK(strcmp(scalar_of(yaml_root(&document)), "hello") == 0);

    yaml_document_free(&document);
}

static void expect_error(const char* text, const char* needle) {
    struct yaml_document document;

    char error[256] = {0};

    CHECK(yaml_parse(text, strlen(text), &document, error, sizeof error) == -1);
    CHECK(strstr(error, needle) != NULL);
}

static void test_rejections(void) {
    expect_error("a:\n\tb: 1\n", "tab indentation");
    expect_error("a:\n    b: 1\n  c: 2\n", "unexpected content");
    expect_error("command: 'unterminated\n", "unterminated quote");
    expect_error("allow: [send, receive]\n", "flow collections");
    expect_error("just: fine\n  stray: value\n", "unexpected content");
}

int main(void) {
    test_flat_mapping();
    test_nested_mapping();
    test_sequence_of_scalars();
    test_sequence_of_mappings();
    test_quotes_comments_and_nulls();
    test_document_scalar();
    test_rejections();

    if (failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);

        return 1;
    }

    printf("astiautils yaml tests ok\n");

    return 0;
}
