#include "config.h"
#include "log.h"
#include "mem_allocator.h"
#include "reversed_frontend.h"

int main(int argc, char *argv[])
{
    restart_log();
    if (init_allocator())
    {
        LOG("ERROR: can not init memory allocator: there are few memory!");
        return 1;
    }

    const char *input_filename = argc > 1 ? argv[1] : DEFAULT_INPUT_FILE_NAME;
    const char *output_filename = argc > 2 ? argv[2] : DEFAULT_OUTPUT_FILE_NAME;

    int res = run_reversed_frontend(input_filename, output_filename);

    free_all();
    close_log();

    return res;
}
