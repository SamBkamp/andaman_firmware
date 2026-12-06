#include "generic_util.h"
#include <time.h>
#include "prot.h"
#include "esp_log.h"
#include "esp_intr_alloc.h"
#include "esp_attr.h"
#include "driver/gpio.h"
#include <stdint.h>
#include "esp_netif_sntp.h"
#include "esp_err.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "nvs/nvs_driver.h"
#include <time.h>
#include <sys/time.h>
#include <stdbool.h>

static const char *TAG = "ANDAMAN_DOSER";
static const char *error_activelow[] = {"ERROR", "OK"};

void note_reset_reason(){
  switch(esp_reset_reason()){
  case ESP_RST_PANIC:
    ESP_LOGI(TAG, "Reset due to panic");
    break;
  case ESP_RST_BROWNOUT:
    ESP_LOGI(TAG, "Reset due to brownout");
    break;
  case ESP_RST_PWR_GLITCH:
    ESP_LOGI(TAG, "Reset due to power glitch");
    break;
  case ESP_RST_POWERON:
    ESP_LOGI(TAG, "Reset due to USB command");
    break;
  case ESP_RST_INT_WDT:
    ESP_LOGI(TAG, "Reset due to software reset");
    break;
  case ESP_RST_TASK_WDT:
    ESP_LOGI(TAG, "Reset due to watch dog timer");
    break;
  case ESP_RST_DEEPSLEEP:
    ESP_LOGI(TAG, "Reset due to deep sleep wake");
    break;
  case ESP_RST_SDIO:
    ESP_LOGI(TAG, "Reset due to SDIO");
    break;
  case ESP_RST_JTAG:
    ESP_LOGI(TAG, "Reset due to JTAG");
    break;
  case ESP_RST_EFUSE:
    ESP_LOGI(TAG, "Reset due to efuse error");
    break;
  default:
    ESP_LOGI(TAG, "Unknown reset reason");
    break;
  }
}

void update_sys_time(void){
  esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
  esp_netif_sntp_init(&config);
  ESP_ERROR_CHECK(esp_netif_sntp_sync_wait(pdMS_TO_TICKS(3000)));
}

bool update_sys_time_from_long(time_t unix_time){
  struct timeval tv = {
    .tv_sec = unix_time,
    .tv_usec = 0
  };

  return settimeofday(&tv, NULL) == 0;
}


void print_time(program_context *p_ctx){
  time_t now;
  char strftime_buf[64];
  struct tm timeinfo;

  time(&now);
  setenv("TZ", p_ctx->tz, 1); //unix is fucking weird about timezones
  tzset();
  localtime_r(&now, &timeinfo);
  strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
  ESP_LOGI(TAG, "The current date/time is: %s", strftime_buf);
  ESP_LOGI(TAG, "timezone: %s", p_ctx->tz);

}

//loads data using the load() function, if the blob doesn't exist, itll store default data
//using the store() function with the def_val argument
esp_err_t load_or_default(nvs_load_cb load, nvs_store_cb store, void* data, void* def_val){

  esp_err_t nvs_load_err = load(data);

  switch(nvs_load_err){
  case ESP_ERR_NVS_NOT_FOUND:
    ESP_LOGI(TAG, "no NWS data found for param, storing default...");
    store(def_val);
    break;
  case ESP_OK:
    break;
  default:
    ESP_ERROR_CHECK(nvs_load_err);
    return nvs_load_err;
    break;
  }

  return ESP_OK;
}


uint8_t wake_driver(){
  gpio_set_level(PIN_SLEEPB, 1);
  gpio_set_level(PIN_ENABLE, 1);
  vTaskDelay(pdMS_TO_TICKS(50)); //driver needs a little bit of time to startup
  return gpio_get_level(PIN_FAULTB);
}

uint8_t sleep_driver(){
  //driver sleep
  gpio_set_level(PIN_SLEEPB, 0);
  gpio_set_level(PIN_ENABLE, 0);
  vTaskDelay(pdMS_TO_TICKS(50)); //driver needs a little bit of time to startup
  return gpio_get_level(PIN_FAULTB);
}


void init_gpio_pins(){
  gpio_config_t output_io_conf = {
    .intr_type = GPIO_INTR_DISABLE,
    .mode = GPIO_MODE_OUTPUT,
    .pin_bit_mask = GPIO_OUTPUT_PIN_REG,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .pull_up_en = GPIO_PULLUP_DISABLE
  };
  gpio_config(&output_io_conf);

  gpio_config_t input_io_conf = {
    .intr_type = GPIO_INTR_DISABLE,
    .mode = GPIO_MODE_INPUT,
    .pin_bit_mask = GPIO_INPUT_PIN_MASK,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .pull_up_en = GPIO_PULLUP_ENABLE
  };
  gpio_config(&input_io_conf);
}


void unrecoverable_error_state(void){

  while(true){
    gpio_set_level(PIN_LED_ERROR, 1);
    vTaskDelay(pdMS_TO_TICKS(1000));
    gpio_set_level(PIN_LED_ERROR, 0);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }

}
