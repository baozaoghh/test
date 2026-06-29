#ifndef __APP_PARAM_H
#define __APP_PARAM_H

#include <stdint.h>
#include <stdbool.h>

#define APP_PARAM_MAGIC     0x50415241u  /* 'PARA' */
#define APP_PARAM_VERSION   0x0001u

typedef struct
{
    uint32_t magic;
    uint16_t version;

    uint16_t slave_id;
    uint16_t baudrate_code;
    uint16_t work_mode;
    uint16_t comm_timeout_ms;
    uint16_t safe_do_state;

    uint32_t crc32;
} app_param_t;

void AppParam_SetDefault(app_param_t *param);
bool AppParam_Load(app_param_t *param);
bool AppParam_Save(const app_param_t *param);
uint32_t AppParam_CalcCRC32(const app_param_t *param);

#endif
