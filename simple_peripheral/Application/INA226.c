
/******************************************************************************
 * ina226.c - INA226 电流/功率监测芯片驱动
 * 
 * 用于 CC2640R2 BLE 项目
 ******************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include <string.h>
#include <ti/drivers/I2C.h>
#include "Board.h"
#include "ina226.h"

/*********************************************************************
 * LOCAL VARIABLES
 */
static I2C_Handle i2cHandle = NULL;
static float currentLSB = 0;    // 电流 LSB (A/bit)
static float powerLSB = 0;      // 功率 LSB (W/bit)

/*********************************************************************
 * LOCAL FUNCTIONS
 */

/**
 * @brief   读取 16 位寄存器
 */
static bool INA226_readReg(uint8_t regAddr, uint16_t *value)
{
    I2C_Transaction transaction;
    uint8_t txBuf[1] = {regAddr};
    uint8_t rxBuf[2] = {0};

    transaction.slaveAddress = INA226_ADDR;
    transaction.writeBuf = txBuf;
    transaction.writeCount = 1;
    transaction.readBuf = rxBuf;
    transaction.readCount = 2;

    if (I2C_transfer(i2cHandle, &transaction)) {
        *value = ((uint16_t)rxBuf[0] << 8) | rxBuf[1];
        return true;
    }
    return false;
}

/**
 * @brief   写入 16 位寄存器
 */
static bool INA226_writeReg(uint8_t regAddr, uint16_t value)
{
    I2C_Transaction transaction;
    uint8_t txBuf[3];

    txBuf[0] = regAddr;
    txBuf[1] = (value >> 8) & 0xFF;
    txBuf[2] = value & 0xFF;

    transaction.slaveAddress = INA226_ADDR;
    transaction.writeBuf = txBuf;
    transaction.writeCount = 3;
    transaction.readBuf = NULL;
    transaction.readCount = 0;

    return I2C_transfer(i2cHandle, &transaction);
}

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

bool INA226_init(void)
{
    I2C_Params i2cParams;

    // 如果已经初始化过，先关闭
    if (i2cHandle != NULL) {
        I2C_close(i2cHandle);
        i2cHandle = NULL;
    }

    I2C_init();
    I2C_Params_init(&i2cParams);
    i2cParams.bitRate = I2C_400kHz;

    i2cHandle = I2C_open(Board_I2C0, &i2cParams);

    return (i2cHandle != NULL);
}

void INA226_close(void)
{
    if (i2cHandle != NULL) {
        I2C_close(i2cHandle);
        i2cHandle = NULL;
    }
}

bool INA226_checkConnection(void)
{
    uint16_t manufId, dieId;

    if (!INA226_readReg(INA226_REG_MANUF_ID, &manufId)) {
        return false;
    }

    if (!INA226_readReg(INA226_REG_DIE_ID, &dieId)) {
        return false;
    }

    // 制造商ID应该是 0x5449 ("TI")
    // 芯片ID应该是 0x2260
    return (manufId == 0x5449) && (dieId == 0x2260);
}

bool INA226_configure(float shuntResistor_mOhm, float maxCurrent_A)
{
    uint16_t config;
    uint16_t calibValue;

    // 1. 复位芯片
    if (!INA226_writeReg(INA226_REG_CONFIG, INA226_CONFIG_RESET)) {
        return false;
    }

    // 等待复位完成 (简单延时)
    volatile uint32_t i;
    for (i = 0; i < 10000; i++);

    // 2. 配置寄存器
    // 平均16次, 转换时间1.1ms, 连续测量分流和总线电压
    config = INA226_CONFIG_AVG_16 |
             INA226_CONFIG_VBUS_1100US |
             INA226_CONFIG_VSH_1100US |
             INA226_CONFIG_MODE_CONT_SH_BUS;

    if (!INA226_writeReg(INA226_REG_CONFIG, config)) {
        return false;
    }

    // 3. 计算并设置校准值
    // Current_LSB = Max_Expected_Current / 2^15
    currentLSB = maxCurrent_A / 32768.0f;

    // CAL = 0.00512 / (Current_LSB * R_shunt)
    // R_shunt 单位是欧姆，需要从毫欧转换
    float shuntResistor_Ohm = shuntResistor_mOhm / 1000.0f;
    calibValue = (uint16_t)(0.00512f / (currentLSB * shuntResistor_Ohm));

    // Power_LSB = 25 * Current_LSB
    powerLSB = 25.0f * currentLSB;

    if (!INA226_writeReg(INA226_REG_CALIB, calibValue)) {
        return false;
    }

    return true;
}

bool INA226_readBusVoltage(float *voltage_mV)
{
    uint16_t raw;

    if (!INA226_readReg(INA226_REG_BUS_VOLT, &raw)) {
        return false;
    }

    // LSB = 1.25mV
    *voltage_mV = (float)raw * 1.25f;
    return true;
}

bool INA226_readShuntVoltage(float *voltage_uV)
{
    uint16_t raw;
    int16_t signedRaw;

    if (!INA226_readReg(INA226_REG_SHUNT_VOLT, &raw)) {
        return false;
    }

    // 有符号数转换
    signedRaw = (int16_t)raw;

    // LSB = 2.5uV
    *voltage_uV = (float)signedRaw * 2.5f;
    return true;
}

bool INA226_readCurrent(float *current_mA)
{
    uint16_t raw;
    int16_t signedRaw;

    if (currentLSB == 0) {
        return false;  // 未配置校准
    }

    if (!INA226_readReg(INA226_REG_CURRENT, &raw)) {
        return false;
    }

    // 有符号数转换
    signedRaw = (int16_t)raw;

    // 转换为 mA
    *current_mA = (float)signedRaw * currentLSB * 1000.0f;
    return true;
}

bool INA226_readPower(float *power_mW)
{
    uint16_t raw;

    if (powerLSB == 0) {
        return false;  // 未配置校准
    }

    if (!INA226_readReg(INA226_REG_POWER, &raw)) {
        return false;
    }

    // 转换为 mW
    *power_mW = (float)raw * powerLSB * 1000.0f;
    return true;
}

bool INA226_readAll(INA226_Data_t *data)
{
    if (data == NULL) {
        return false;
    }

    bool success = true;

    success &= INA226_readBusVoltage(&data->busVoltage_mV);
    success &= INA226_readShuntVoltage(&data->shuntVoltage_uV);
    success &= INA226_readCurrent(&data->current_mA);
    success &= INA226_readPower(&data->power_mW);

    return success;
}

/*********************************************************************
 * BLE 传输用的原始值获取函数
 * 返回 32 位整数，通过 BLE 发送后由 APP 端还原为浮点数
 *********************************************************************/

bool INA226_getRawBusVoltage(uint32_t *rawValue)
{
    float voltage_mV;
    if (!INA226_readBusVoltage(&voltage_mV)) {
        return false;
    }
    // 乘以100保留2位小数，例如 12345.67mV -> 1234567
    *rawValue = (uint32_t)(voltage_mV * 100.0f);
    return true;
}

bool INA226_getRawCurrent(uint32_t *rawValue)
{
    float current_mA;
    if (!INA226_readCurrent(&current_mA)) {
        return false;
    }
    // 乘以100保留2位小数，例如 1234.56mA -> 123456
    // 注意电流可能为负，这里假设总是正向
    if (current_mA < 0) {
        current_mA = -current_mA;  // 取绝对值
    }
    *rawValue = (uint32_t)(current_mA * 100.0f);
    return true;
}

bool INA226_getRawPower(uint32_t *rawValue)
{
    float power_mW;
    if (!INA226_readPower(&power_mW)) {
        return false;
    }
    // 乘以100保留2位小数，例如 1234.56mW -> 123456
    *rawValue = (uint32_t)(power_mW * 100.0f);
    return true;
}

/*********************************************************************
 * 调试函数
 *********************************************************************/

bool INA226_readRegister(uint8_t regAddr, uint16_t *value)
{
    if (i2cHandle == NULL) {
        return false;
    }
    return INA226_readReg(regAddr, value);
}

bool INA226_testComm(uint16_t *value)
{
    if (i2cHandle == NULL) {
        return false;
    }

    // 读取制造商ID寄存器 (0xFE)
    // 正常应该返回 0x5449 ("TI")
    return INA226_readReg(INA226_REG_MANUF_ID, value);
}
