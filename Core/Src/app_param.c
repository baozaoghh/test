#include "app_param.h"
#include "stm32f1xx_hal.h"

/* STM32F103C8T6: last 1 KB page when Flash is 64 KB. Adjust if your chip differs. */
#define APP_PARAM_FLASH_ADDR  ((uint32_t)0x0800FC00u)
#define APP_PARAM_FLASH_PAGE_SIZE 1024u

static uint32_t crc32_simple(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1u) crc = (crc >> 1) ^ 0xEDB88320u;
            else          crc = (crc >> 1);
        }
    }
    return ~crc;
}

void AppParam_SetDefault(app_param_t *param)
{
    param->magic = APP_PARAM_MAGIC;
    param->version = APP_PARAM_VERSION;
    param->slave_id = 17;
    param->baudrate_code = 1152;
    param->work_mode = 0;
    param->comm_timeout_ms = 1000;
    param->safe_do_state = 0;
    param->crc32 = AppParam_CalcCRC32(param);
}

uint32_t AppParam_CalcCRC32(const app_param_t *param)
{
    return crc32_simple((const uint8_t *)param, sizeof(app_param_t) - sizeof(uint32_t));
}

bool AppParam_Load(app_param_t *param)
{
    const app_param_t *flash_param = (const app_param_t *)APP_PARAM_FLASH_ADDR;
    *param = *flash_param;

    if (param->magic != APP_PARAM_MAGIC) return false;
    if (param->version != APP_PARAM_VERSION) return false;
    if (param->crc32 != AppParam_CalcCRC32(param)) return false;
    if (param->slave_id < 1 || param->slave_id > 247) return false;
    if (param->comm_timeout_ms < 100 || param->comm_timeout_ms > 60000) return false;
    if (!(param->baudrate_code == 96   ||
      param->baudrate_code == 192  ||
      param->baudrate_code == 384  ||
      param->baudrate_code == 576  ||
      param->baudrate_code == 1152))
		{
			return false;
		}
    if (param->work_mode > 1) return false;

    return true;
}

bool AppParam_Save(const app_param_t *param)
{
    app_param_t temp = *param;
    temp.magic = APP_PARAM_MAGIC;
    temp.version = APP_PARAM_VERSION;
    temp.crc32 = AppParam_CalcCRC32(&temp);

    HAL_FLASH_Unlock();

    FLASH_EraseInitTypeDef erase = {0};
    uint32_t page_error = 0;
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = APP_PARAM_FLASH_ADDR;
    erase.NbPages = 1;

    if (HAL_FLASHEx_Erase(&erase, &page_error) != HAL_OK) {
        HAL_FLASH_Lock();
        return false;
    }

    const uint16_t *p = (const uint16_t *)&temp;
    for (uint32_t i = 0; i < sizeof(app_param_t) / 2u; i++) {
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,
                              APP_PARAM_FLASH_ADDR + i * 2u,
                              p[i]) != HAL_OK) {
            HAL_FLASH_Lock();
            return false;
        }
    }

    HAL_FLASH_Lock();
    return true;
}
