#ifndef CONFIG_H
#define CONFIG_H

#include <stdlib.h>

// #define DISABLE_LOGS

#define RED_COLOR "\x1b[31m"
#define GREEN_COLOR "\x1b[32m"
#define BLUE_COLOR "\x1b[34m"
#define YELLOW_COLOR "\x1b[33m"
#define CYAN_COLOR "\x1b[36m"
#define GREY_COLOR "\033[90m"
#define RESET_COLOR "\x1b[0m"

#define free_ptr(p) \
    {               \
        free(p);    \
        p = NULL;   \
    }

const char DOT_FILE_NAME[] = "log/generated_graph.dot";
const char LOGFILE_NAME[] = "log/log.html";
const char LOG_DIRECTORY[] = "log";
const char GRAPH_DIRECTORY[] = "log";
const char PROGRAM_NAME[] = "kihap_lang (backend)";

const char DEFAULT_INPUT_FILE_NAME[] = "../output.ast";
const char DEFAULT_OUTPUT_FILE_NAME[] = "../assembler.txt";

const size_t MAX_FILENAME_LENGTH = 100;
const size_t MAX_SYS_COMMAND_LENGTH = 200;
const size_t MAX_NODE_DATA_LENGTH = 200;
const size_t MAX_NAMES_COUNT = 200;
const size_t MAX_ASM_LINE_LENGTH = 200;

const double EPSILON = 1e-6;

#endif // CONFIG_H
