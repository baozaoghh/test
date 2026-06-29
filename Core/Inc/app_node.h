#ifndef __APP_NODE_H
#define __APP_NODE_H


#include <stdint.h>
#include <stdbool.h>

/* ===================== Modbus Holding Register Map ===================== */
#define REG_DEV_ID              0x0000  /* RO: device id */
#define REG_FW_VERSION          0x0001  /* RO: firmware version, e.g. 0x0100 */
#define REG_SYSTEM_STATUS       0x0002  /* RO: idle/running/error */
#define REG_ERROR_CODE          0x0003  /* RO: current error code */
#define REG_DI_STATE            0x0004  /* RO: digital input bit map */
#define REG_DO_STATE            0x0005  /* RW: digital output bit map */
#define REG_SAFE_DO_STATE       0x0006  /* RW/NV: safe output after communication timeout */
#define REG_WORK_MODE           0x0007  /* RW/NV: manual/auto */
#define REG_COMM_TIMEOUT_MS     0x0008  /* RW/NV: communication watchdog timeout */
#define REG_SLAVE_ID            0x0009  /* RW/NV: Modbus slave address */
#define REG_BAUDRATE_CODE       0x000A  /* RW/NV: 0=9600,1=19200,2=115200 */
#define REG_SAVE_CMD            0x000B  /* WO: write 0xA55A to save parameters */
#define REG_REBOOT_CMD          0x000C  /* WO: reserved */

#define REG_RX_COUNT            0x0010  /* RO: valid received frames */
#define REG_TX_COUNT            0x0011  /* RO: transmitted frames */
#define REG_ERR_COUNT           0x0012  /* RO: protocol error count */
#define REG_TIMEOUT_COUNT       0x0013  /* RO: communication timeout count */
#define REG_APP_TASK_HB         0x0014  /* RO: application task heartbeat */
#define REG_MODBUS_TASK_HB      0x0015  /* RO: Modbus task heartbeat, optional */
#define REG_STACK_MIN_FREE      0x0016  /* RO: reserved for stack high-water mark */

#define REG_COUNT               0x0017

/* ===================== Value Definition ===================== */
#define APP_DEV_ID              0x0103
#define APP_FW_VERSION          0x0100

#define WORK_MODE_MANUAL        0u
#define WORK_MODE_AUTO          1u

#define SYS_STATUS_IDLE         0u
#define SYS_STATUS_RUNNING      1u
#define SYS_STATUS_ERROR        2u

#define APP_ERR_NONE            0u
#define APP_ERR_COMM_TIMEOUT    1u
#define APP_ERR_PARAM_RANGE     2u
#define APP_ERR_FLASH_SAVE      3u
#define APP_ERR_TASK_FAULT      4u

#define SAVE_PARAM_CMD          0xA55Au
#define REBOOT_CMD              0x5AA5u

/* These functions are used by the AppTask. */
void AppNode_Init(uint16_t *regs);
void AppNode_Process(uint16_t *regs);
void AppNode_UpdateModbusStat(uint16_t rx, uint16_t tx, uint16_t err);

/* These functions are used by Modbus callback layer if you add callbacks. */
bool AppNode_ModbusRead(uint16_t addr, uint16_t *value, void *ctx);
bool AppNode_ModbusCanWrite(uint16_t addr, uint16_t value, void *ctx);
bool AppNode_ModbusWrite(uint16_t addr, uint16_t value, void *ctx);
void AppNode_OnModbusFrameOK(void *ctx);

#endif

