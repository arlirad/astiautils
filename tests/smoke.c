#include <astia/utils/help.h>

int main(void) {
    static const cu_option options[] = {
        {'n', "name", "VALUE", "print a name"},
        {0, "version", 0, "output version information and exit"},
    };

    return cu_help_options("smoke", "[OPTION]...", "A tiny consumer of libastiautils.",
                           options, sizeof options / sizeof options[0]);
}
