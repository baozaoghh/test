
#include "app_param.h"
#include "app_node.h"
#include "cmsis_os.h"
#include "main.h"

/* If you add app_param.c later, include it here and replace TODO area. */
/* #include "app_param.h" */

static uint16_t *s_regs = 0;
static uint32_t s_last_comm_tick = 0;
static uint16_t s_last_rx_count = 0;
static uint16_t s_last_tx_count = 0;
static uint8_t  s_comm_timeout_latched = 0;

/* DI 输入消抖相关 */
#define DI_DEBOUNCE_COUNT    3u

static uint16_t s_di_last_sample = 0;
static uint16_t s_di_stable_state = 0;
static uint8_t  s_di_same_count = 0;

static uint16_t AppNode_ReadDI_Raw(void);
static void AppNode_ScanDI(void);

static void AppNode_SetError(uint16_t err)
{
    s_regs[REG_ERROR_CODE] = err;
    if (err == APP_ERR_NONE) {
        s_regs[REG_SYSTEM_STATUS] = (s_regs[REG_WORK_MODE] == WORK_MODE_AUTO) ? SYS_STATUS_RUNNING : SYS_STATUS_IDLE;
    } else {
        s_regs[REG_SYSTEM_STATUS] = SYS_STATUS_ERROR;
    }
}

static void AppNode_ApplyOutput(uint16_t do_state)
{
    /* bit0 controls LED now. You can map bit1..bitN to relays later. */
    HAL_GPIO_WritePin(LED_GPIO_Port,
                      LED_Pin,
                      (do_state & 0x0001u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void AppNode_SetSafeOutput(void)
{
    s_regs[REG_DO_STATE] = s_regs[REG_SAFE_DO_STATE];
    AppNode_ApplyOutput(s_regs[REG_DO_STATE]);
}

void AppNode_Init(uint16_t *regs)
{
        s_regs = regs;

    /*
     * 1. 先初始化默认寄存器
     */
    s_regs[REG_DEV_ID] = APP_DEV_ID;
    s_regs[REG_FW_VERSION] = APP_FW_VERSION;
    s_regs[REG_SYSTEM_STATUS] = SYS_STATUS_IDLE;
    s_regs[REG_ERROR_CODE] = APP_ERR_NONE;

    s_regs[REG_DI_STATE] = 0;
    s_regs[REG_DO_STATE] = 0;
    s_regs[REG_SAFE_DO_STATE] = 0;
    s_regs[REG_WORK_MODE] = WORK_MODE_MANUAL;
    s_regs[REG_COMM_TIMEOUT_MS] = 1000;
    s_regs[REG_SLAVE_ID] = 17;
    s_regs[REG_BAUDRATE_CODE] = 1152;

    s_regs[REG_SAVE_CMD] = 0;
    s_regs[REG_REBOOT_CMD] = 0;

    s_regs[REG_RX_COUNT] = 0;
    s_regs[REG_TX_COUNT] = 0;
    s_regs[REG_ERR_COUNT] = 0;
    s_regs[REG_TIMEOUT_COUNT] = 0;
    s_regs[REG_APP_TASK_HB] = 0;
    s_regs[REG_MODBUS_TASK_HB] = 0;
    s_regs[REG_STACK_MIN_FREE] = 0;

    /*
     * 2. 再尝试从 Flash 加载参数
     * 如果 Flash 参数合法，就覆盖默认配置
     * 如果 Flash 参数非法，就继续使用默认配置
     */
    app_param_t param;

    if (AppParam_Load(&param) == true)
    {
        s_regs[REG_SLAVE_ID] = param.slave_id;
        s_regs[REG_BAUDRATE_CODE] = param.baudrate_code;
        s_regs[REG_WORK_MODE] = param.work_mode;
        s_regs[REG_COMM_TIMEOUT_MS] = param.comm_timeout_ms;
        s_regs[REG_SAFE_DO_STATE] = param.safe_do_state;
    }
 /*
     * DI 输入状态初始化
     */
    s_di_last_sample = AppNode_ReadDI_Raw();
    s_di_stable_state = s_di_last_sample;
    s_di_same_count = 0;
    s_regs[REG_DI_STATE] = s_di_stable_state;
    /*
     * 3. 初始化运行状态变量
     */
    s_last_comm_tick = osKernelGetTickCount();
    s_last_rx_count = 0;
    s_last_tx_count = 0;
    s_comm_timeout_latched = 0;
	
}

static bool AppNode_SaveParamToFlash(void)
{
    if (s_regs == NULL)
    {
        return false;
    }

    app_param_t param;

    param.slave_id        = s_regs[REG_SLAVE_ID];
    param.baudrate_code   = s_regs[REG_BAUDRATE_CODE];
    param.work_mode       = s_regs[REG_WORK_MODE];
    param.comm_timeout_ms = s_regs[REG_COMM_TIMEOUT_MS];
    param.safe_do_state   = s_regs[REG_SAFE_DO_STATE];

    if (AppParam_Save(&param) == true)
    {
        s_regs[REG_ERROR_CODE] = APP_ERR_NONE;
        return true;
    }
    else
    {
        s_regs[REG_ERROR_CODE] = APP_ERR_FLASH_SAVE;
        s_regs[REG_SYSTEM_STATUS] = SYS_STATUS_ERROR;
        return false;
    }
}

static uint16_t AppNode_ReadDI_Raw(void)
{
    uint16_t state = 0;

    /*
     * 默认按键为上拉输入：
     * 松开 = GPIO_PIN_SET
     * 按下 = GPIO_PIN_RESET
     *
     * 这里统一转换成：
     * 按下 = 1
     * 松开 = 0
     */

    if (HAL_GPIO_ReadPin(DI1_GPIO_Port, DI1_Pin) == GPIO_PIN_RESET)
    {
        state |= 0x0001u;   // PB11 -> bit0
    }

    if (HAL_GPIO_ReadPin(DI2_GPIO_Port, DI2_Pin) == GPIO_PIN_RESET)
    {
        state |= 0x0002u;   // PB1 -> bit1
    }

    return state;
}


static void AppNode_ScanDI(void)
{
    uint16_t sample = AppNode_ReadDI_Raw();

    if (sample == s_di_last_sample)
    {
        if (s_di_same_count < DI_DEBOUNCE_COUNT)
        {
            s_di_same_count++;
        }
    }
    else
    {
        s_di_last_sample = sample;
        s_di_same_count = 0;
    }

    /*
     * 连续多次采样一致后，才认为输入稳定
     */
    if (s_di_same_count >= DI_DEBOUNCE_COUNT)
    {
        s_di_stable_state = sample;

        if (s_regs != NULL)
        {
            s_regs[REG_DI_STATE] = s_di_stable_state;
        }
    }
}

void AppNode_UpdateModbusStat(uint16_t rx, uint16_t tx, uint16_t err)
{
    if (s_regs == 0) return;

    s_regs[REG_RX_COUNT] = rx;
    s_regs[REG_TX_COUNT] = tx;
    s_regs[REG_ERR_COUNT] = err;

    if (tx != s_last_tx_count) {
        s_last_tx_count = tx;
        s_last_comm_tick = osKernelGetTickCount();
        s_comm_timeout_latched = 0;
        if (s_regs[REG_ERROR_CODE] == APP_ERR_COMM_TIMEOUT) {
            AppNode_SetError(APP_ERR_NONE);
        }
    }
}

void AppNode_Process(uint16_t *regs)
{
    if (regs == NULL)
    {
        return;
    }

    s_regs = regs;

    /*
     * 1. 扫描 DI 输入并更新 REG_DI_STATE
     */
    AppNode_ScanDI();

    /*
     * 2. 输出刷新
     */
    AppNode_ApplyOutput(s_regs[REG_DO_STATE]);

    /*
     * 3. 工作模式状态
     */
    if (s_regs[REG_ERROR_CODE] == APP_ERR_NONE)
    {
        s_regs[REG_SYSTEM_STATUS] =
            (s_regs[REG_WORK_MODE] == WORK_MODE_AUTO) ? SYS_STATUS_RUNNING : SYS_STATUS_IDLE;
    }

    /*
     * 4. 通信超时保护
     */
    uint32_t now = osKernelGetTickCount();
    uint32_t timeout_ms = s_regs[REG_COMM_TIMEOUT_MS];

    if (timeout_ms < 100u) timeout_ms = 100u;
    if (timeout_ms > 60000u) timeout_ms = 60000u;

    if ((now - s_last_comm_tick) > timeout_ms)
    {
        if (s_comm_timeout_latched == 0)
        {
            s_comm_timeout_latched = 1;
            s_regs[REG_TIMEOUT_COUNT]++;
            AppNode_SetSafeOutput();
            AppNode_SetError(APP_ERR_COMM_TIMEOUT);
        }
    }

    /*
     * 5. 任务心跳
     */
    s_regs[REG_APP_TASK_HB]++;
}

bool AppNode_ModbusRead(uint16_t addr, uint16_t *value, void *ctx)
{
    (void)ctx;
    if (s_regs == 0 || value == 0 || addr >= REG_COUNT) return false;

    if (addr == REG_SAVE_CMD || addr == REG_REBOOT_CMD) {
        *value = 0;
        return true;
    }

    *value = s_regs[addr];
    return true;
}

bool AppNode_ModbusCanWrite(uint16_t addr, uint16_t value, void *ctx)
{
    (void)ctx;

    switch (addr)
    {
        case REG_DO_STATE:
            return true;

        case REG_SAFE_DO_STATE:
            return true;

        case REG_WORK_MODE:
            if (value == WORK_MODE_MANUAL || value == WORK_MODE_AUTO)
            {
                return true;
            }
            return false;

        case REG_COMM_TIMEOUT_MS:
            if (value >= 100 && value <= 60000)
            {
                return true;
            }
            return false;

        case REG_SLAVE_ID:
            if (value >= 1 && value <= 247)
            {
                return true;
            }
            return false;

        case REG_BAUDRATE_CODE:
            /*
             * 这里先简单允许几个波特率编码。
             * 例如 96 = 9600, 192 = 19200, 384 = 38400, 1152 = 115200
             */
            if (value == 96 || value == 192 || value == 384 || value == 576 || value == 1152)
            {
                return true;
            }
            return false;

        case REG_SAVE_CMD:
            /*
             * 只允许写保存命令或清零
             */
            if (value == SAVE_PARAM_CMD || value == 0)
            {
                return true;
            }
            return false;

        default:
            /*
             * 其他寄存器默认只读
             */
            return false;
    }
}

bool AppNode_ModbusWrite(uint16_t addr, uint16_t value, void *ctx)
{
    (void)ctx;

    if (s_regs == NULL)
    {
        return false;
    }

    if (AppNode_ModbusCanWrite(addr, value, ctx) == false)
    {
        return false;
    }

    switch (addr)
    {
        case REG_DO_STATE:
            s_regs[REG_DO_STATE] = value;
            break;

        case REG_SAFE_DO_STATE:
            s_regs[REG_SAFE_DO_STATE] = value;
            break;

        case REG_WORK_MODE:
            s_regs[REG_WORK_MODE] = value;
            break;

        case REG_COMM_TIMEOUT_MS:
            s_regs[REG_COMM_TIMEOUT_MS] = value;
            break;

        case REG_SLAVE_ID:
            /*
             * 第一版先只保存到寄存器。
             * 不要立即修改 ModbusH.u8id。
             * 让它复位后生效，或者后续再做动态生效。
             */
            s_regs[REG_SLAVE_ID] = value;
            break;

        case REG_BAUDRATE_CODE:
            /*
             * 第一版先只保存寄存器值。
             * 不要立即重配 USART。
             */
            s_regs[REG_BAUDRATE_CODE] = value;
            break;

        case REG_SAVE_CMD:
            if (value == SAVE_PARAM_CMD)
            {
                /*
                 * 写入 0xA55A 后触发 Flash 保存
                 */
                if (AppNode_SaveParamToFlash() == true)
                {
                    s_regs[REG_SAVE_CMD] = 0;
                    return true;
                }
                else
                {
                    s_regs[REG_SAVE_CMD] = 0;
                    return false;
                }
            }
            else
            {
                s_regs[REG_SAVE_CMD] = 0;
            }
            break;

        default:
            return false;
    }

    return true;
}


void AppNode_OnModbusFrameOK(void *ctx)
{
    (void)ctx;
    if (s_regs == 0) return;
    s_last_comm_tick = osKernelGetTickCount();
    s_comm_timeout_latched = 0;
}
