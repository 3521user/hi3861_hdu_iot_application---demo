#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "cJSON.h"
#include "hi_uart.h"
#include "hi_io.h"

int parse_json_data(uint8_t *pstr);