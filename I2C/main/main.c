
// ============================================================
//  ESP-IDF I2C Template
//  Change the defines below — nothing else needs to touch.
// ============================================================

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_check.h"          // <-- add this, needed for ESP_RETURN_ON_ERROR
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* ── CHANGE THESE ──────────────────────────────────────── */
#define I2C_MASTER_SCL_IO       25          // SCL GPIO
#define I2C_MASTER_SDA_IO       26          // SDA GPIO
#define I2C_MASTER_FREQ_HZ      100000      // 100 kHz standard / 400000 fast
#define DEVICE_ADDR             0x68        // 7-bit device address
#define REG_ADDR                0x3B        // register to read / write
#define READ_LEN                2           // bytes to read
/* ─────────────────────────────────────────────────────── */

static const char *TAG = "i2c_template";

static i2c_master_bus_handle_t  bus_handle;
static i2c_master_dev_handle_t  dev_handle;

/* ── init ───────────────────────────────────────────────── */
static esp_err_t i2c_init(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port          = I2C_NUM_0,
        .sda_io_num        = I2C_MASTER_SDA_IO,
        .scl_io_num        = I2C_MASTER_SCL_IO,
        .clk_source        = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &bus_handle),
                        TAG, "bus init failed");

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address  = DEVICE_ADDR,
        .scl_speed_hz    = I2C_MASTER_FREQ_HZ,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(bus_handle, &dev_cfg, &dev_handle),
                        TAG, "device add failed");

    return ESP_OK;
}

/* ── read bytes from a register ────────────────────────── */
static esp_err_t i2c_read_reg(uint8_t reg, uint8_t *buf, size_t len)
{
    return i2c_master_transmit_receive(
        dev_handle,
        &reg, 1,          // write register address
        buf,  len,         // then read response
        pdMS_TO_TICKS(100)
    );
}

/* ── write one byte to a register ───────────────────────── */
static esp_err_t i2c_write_reg(uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = { reg, value };
    return i2c_master_transmit(
        dev_handle,
        buf, sizeof(buf),
        pdMS_TO_TICKS(100)
    );
}

/* ── app_main ───────────────────────────────────────────── */
void app_main(void)
{
    ESP_ERROR_CHECK(i2c_init());
    ESP_LOGI(TAG, "I2C initialised. addr=0x%02X reg=0x%02X",
             DEVICE_ADDR, REG_ADDR);

    uint8_t data[READ_LEN];
    i2c_write_reg(0x6B, 0x00);

    while (1) {
        esp_err_t ret = i2c_read_reg(REG_ADDR, data, READ_LEN);
        if (ret == ESP_OK) {
            // combine two bytes into a 16-bit value (MSB first)
            uint16_t raw = (data[0] << 8) | data[1];
            ESP_LOGI(TAG, "raw=0x%04X  (%u)", raw, raw);
        } else {
            ESP_LOGE(TAG, "read failed: %s", esp_err_to_name(ret));
        }

        // example write — comment out if not needed
        // i2c_write_reg(REG_ADDR, 0x01);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}