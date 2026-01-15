/******************************************************************************
 * ina226.h - INA226 电流/功率监测芯片驱动头文件
 * 
 * 用于 CC2640R2 BLE 项目
 ******************************************************************************/

#ifndef INA226_H
#define INA226_H

#ifdef __cplusplus
extern "C"
{
#endif

/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include <stdbool.h>

/*********************************************************************
 * CONSTANTS
 */
// INA226 I2C 地址 (A0=GND, A1=GND)
#define INA226_ADDR             0x40

// INA226 寄存器地址
#define INA226_REG_CONFIG       0x00    // 配置寄存器
#define INA226_REG_SHUNT_VOLT   0x01    // 分流电压
#define INA226_REG_BUS_VOLT     0x02    // 总线电压
#define INA226_REG_POWER        0x03    // 功率
#define INA226_REG_CURRENT      0x04    // 电流
#define INA226_REG_CALIB        0x05    // 校准寄存器
#define INA226_REG_MASK_EN      0x06    // 告警掩码/使能
#define INA226_REG_ALERT_LIM    0x07    // 告警限制
#define INA226_REG_MANUF_ID     0xFE    // 制造商ID (0x5449 = "TI")
#define INA226_REG_DIE_ID       0xFF    // 芯片ID (0x2260)

// 配置寄存器位定义
#define INA226_CONFIG_RESET     0x8000  // 复位
#define INA226_CONFIG_AVG_1     0x0000  // 平均次数: 1
#define INA226_CONFIG_AVG_4     0x0200  // 平均次数: 4
#define INA226_CONFIG_AVG_16    0x0400  // 平均次数: 16
#define INA226_CONFIG_AVG_64    0x0600  // 平均次数: 64
#define INA226_CONFIG_AVG_128   0x0800  // 平均次数: 128
#define INA226_CONFIG_AVG_256   0x0A00  // 平均次数: 256
#define INA226_CONFIG_AVG_512   0x0C00  // 平均次数: 512
#define INA226_CONFIG_AVG_1024  0x0E00  // 平均次数: 1024

// 总线电压转换时间
#define INA226_CONFIG_VBUS_140US    0x0000
#define INA226_CONFIG_VBUS_204US    0x0040
#define INA226_CONFIG_VBUS_332US    0x0080
#define INA226_CONFIG_VBUS_588US    0x00C0
#define INA226_CONFIG_VBUS_1100US   0x0100
#define INA226_CONFIG_VBUS_2116US   0x0140
#define INA226_CONFIG_VBUS_4156US   0x0180
#define INA226_CONFIG_VBUS_8244US   0x01C0

// 分流电压转换时间
#define INA226_CONFIG_VSH_140US     0x0000
#define INA226_CONFIG_VSH_204US     0x0008
#define INA226_CONFIG_VSH_332US     0x0010
#define INA226_CONFIG_VSH_588US     0x0018
#define INA226_CONFIG_VSH_1100US    0x0020
#define INA226_CONFIG_VSH_2116US    0x0028
#define INA226_CONFIG_VSH_4156US    0x0030
#define INA226_CONFIG_VSH_8244US    0x0038

// 工作模式
#define INA226_CONFIG_MODE_POWER_DOWN   0x0000
#define INA226_CONFIG_MODE_CONT_SH_BUS  0x0007  // 连续测量分流和总线电压

/*********************************************************************
 * TYPEDEFS
 */

// INA226 测量数据结构
typedef struct {
    float busVoltage_mV;    // 总线电压 (mV)
    float shuntVoltage_uV;  // 分流电压 (uV)
    float current_mA;       // 电流 (mA)
    float power_mW;         // 功率 (mW)
} INA226_Data_t;

/*********************************************************************
 * API FUNCTIONS
 */

/**
 * @brief   初始化 INA226 I2C 接口
 * @return  true: 成功, false: 失败
 */
extern bool INA226_init(void);

/**
 * @brief   关闭 INA226 I2C 连接
 */
extern void INA226_close(void);

/**
 * @brief   检查 INA226 是否连接正常
 * @return  true: 连接正常, false: 连接失败
 */
extern bool INA226_checkConnection(void);

/**
 * @brief   配置 INA226
 * @param   shuntResistor_mOhm  分流电阻值 (毫欧)
 * @param   maxCurrent_A        最大预期电流 (安培)
 * @return  true: 成功, false: 失败
 */
extern bool INA226_configure(float shuntResistor_mOhm, float maxCurrent_A);

/**
 * @brief   读取总线电压
 * @param   voltage_mV  返回电压值 (mV)
 * @return  true: 成功, false: 失败
 */
extern bool INA226_readBusVoltage(float *voltage_mV);

/**
 * @brief   读取分流电压
 * @param   voltage_uV  返回电压值 (uV)
 * @return  true: 成功, false: 失败
 */
extern bool INA226_readShuntVoltage(float *voltage_uV);

/**
 * @brief   读取电流
 * @param   current_mA  返回电流值 (mA)
 * @return  true: 成功, false: 失败
 */
extern bool INA226_readCurrent(float *current_mA);

/**
 * @brief   读取功率
 * @param   power_mW    返回功率值 (mW)
 * @return  true: 成功, false: 失败
 */
extern bool INA226_readPower(float *power_mW);

/**
 * @brief   读取所有数据
 * @param   data    返回所有测量数据
 * @return  true: 成功, false: 失败
 */
extern bool INA226_readAll(INA226_Data_t *data);

/**
 * @brief   获取原始总线电压值 (用于 BLE 传输)
 * @param   rawValue  返回原始 32 位值
 * @return  true: 成功, false: 失败
 */
extern bool INA226_getRawBusVoltage(uint32_t *rawValue);

/**
 * @brief   获取原始电流值 (用于 BLE 传输)
 * @param   rawValue  返回原始 32 位值
 * @return  true: 成功, false: 失败
 */
extern bool INA226_getRawCurrent(uint32_t *rawValue);

/**
 * @brief   获取原始功率值 (用于 BLE 传输)
 * @param   rawValue  返回原始 32 位值
 * @return  true: 成功, false: 失败
 */
extern bool INA226_getRawPower(uint32_t *rawValue);

/**
 * @brief   读取任意寄存器 (调试用)
 * @param   regAddr   寄存器地址
 * @param   value     返回寄存器值
 * @return  true: 成功, false: 失败
 */
extern bool INA226_readRegister(uint8_t regAddr, uint16_t *value);

/**
 * @brief   测试 I2C 通信 (调试用)
 *          读取制造商ID，应该返回 0x5449
 * @param   value     返回读取的值
 * @return  true: 通信成功, false: 通信失败
 */
extern bool INA226_testComm(uint16_t *value);

#ifdef __cplusplus
}
#endif

#endif /* INA226_H */