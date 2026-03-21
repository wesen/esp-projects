#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#include "esp_console.h"
#include "esp_system.h"
#include "esp_err.h"

static int cmd_hello(int argc, char **argv)
{
    (void) argc;
    (void) argv;
    printf("hello from console_repl_lab\n");
    return 0;
}

static int cmd_free(int argc, char **argv)
{
    (void) argc;
    (void) argv;
    printf("%" PRIu32 "\n", esp_get_free_heap_size());
    return 0;
}

static int cmd_echo(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i) {
        if (i > 1) {
            putchar(' ');
        }
        fputs(argv[i], stdout);
    }
    putchar('\n');
    return 0;
}

void register_experiment_commands(void)
{
    const esp_console_cmd_t hello_cmd = {
        .command = "hello",
        .help = "Print a simple greeting",
        .hint = NULL,
        .func = &cmd_hello,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&hello_cmd));

    const esp_console_cmd_t free_cmd = {
        .command = "free",
        .help = "Print the current free heap size",
        .hint = NULL,
        .func = &cmd_free,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&free_cmd));

    const esp_console_cmd_t echo_cmd = {
        .command = "echo",
        .help = "Echo arguments back to the console",
        .hint = NULL,
        .func = &cmd_echo,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&echo_cmd));
}
