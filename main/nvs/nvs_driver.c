#include "nvs.h"
#include "nvs_flash.h"
#include "prot.h"
#include "nvs/nvs_driver.h"
#include "esp_err.h"
#include "generic_util.h"
#include "esp_log.h"

#define NVS_NAMESPACE "AD_DOSER_CFG"
#define NVS_KEY_SCHEDULE "doser_sched"
#define NVS_KEY_CALIBRATION "calibration"
#define NVS_KEY_HWSTATE "hw_state"
#define NVS_KEY_DEVNAME "device_name"
#define NVS_KEY_TOTAL_DOSED "total_dosed"
#define NVS_KEY_SYSTIME "sys_time"
#define NVS_KEY_TZ "time_zone"
#define NVS_KEY_SW_VER "sw_ver"
#define NVS_KEY_BOARD_VER "brd_ver"
#define NVS_KEY_BATCH_VER "batch_ver"


esp_err_t store_sched(void *schedule){
  doser_schedule *sched = (doser_schedule *)schedule;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  if(err != ESP_OK)
    return err;

  err = nvs_set_blob(handle, NVS_KEY_SCHEDULE, sched, sizeof(doser_schedule));
  if(err == ESP_OK)
    err = nvs_commit(handle);

  nvs_close(handle);

  return err;
}

esp_err_t load_schedule(void *schedule){
  doser_schedule *sched = (doser_schedule *)schedule;
  nvs_handle_t handle;
  size_t size = sizeof(doser_schedule);

  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);

  if (err != ESP_OK)
    return err;

  err = nvs_get_blob(handle, NVS_KEY_SCHEDULE, sched, &size);
  nvs_close(handle);

  return err;
}

esp_err_t load_step_calibration(void *steps){
  uint16_t *steps_per_ml = (uint16_t *)steps;
  nvs_handle_t handle;
  size_t size = sizeof(steps_per_ml);

  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);

  if (err != ESP_OK)
    return err;

  err = nvs_get_blob(handle, NVS_KEY_CALIBRATION, steps_per_ml, &size);
  nvs_close(handle);

  return err;
}


esp_err_t store_step_calibration(void *steps){
  uint16_t *steps_per_ml = (uint16_t *)steps;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  if(err != ESP_OK)
    return err;

  err = nvs_set_blob(handle, NVS_KEY_CALIBRATION, steps_per_ml, sizeof(steps_per_ml));
  if(err == ESP_OK)
    err = nvs_commit(handle);

  nvs_close(handle);

  return err;
}


esp_err_t store_tz(void *tz_string){
  char *tz = (char *)tz_string;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  ESP_LOGI("ADN_NVS", "Saving tz: %s", tz);

  if(err != ESP_OK)
    return err;

  err = nvs_set_blob(handle, NVS_KEY_TZ, tz, 7); //timezone string is always max 7 bytes
  if(err == ESP_OK)
    err = nvs_commit(handle);

  nvs_close(handle);

  return err;
}

esp_err_t load_tz(void *tz_string){
  nvs_handle_t handle;
  size_t size = 7;

  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);

  if (err != ESP_OK)
    return err;

  err = nvs_get_blob(handle, NVS_KEY_TZ, tz_string, &size);
  nvs_close(handle);

  if (err != ESP_OK)
    return err;

  ESP_LOGI("ADN_NVS", "Loaded timezone: %s", tz_string);

  setenv("TZ", tz_string, 1); //unix is fucking weird about timezones
  tzset();

  return err;
}

esp_err_t store_systime(void *ignore){
  time_t now = time(NULL);
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  ESP_LOGI("ADN_NVS", "Saving timestamp: %lld", (long long)now);

  if(err != ESP_OK)
    return err;

  err = nvs_set_blob(handle, NVS_KEY_SYSTIME, &now, sizeof(now));
  if(err == ESP_OK)
    err = nvs_commit(handle);

  nvs_close(handle);

  return err;
}



esp_err_t load_systime(void *ignore){
  time_t ret_time;
  nvs_handle_t handle;
  size_t size = sizeof(ret_time);

  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);

  if (err != ESP_OK)
    return err;

  err = nvs_get_blob(handle, NVS_KEY_SYSTIME, &ret_time, &size);
  nvs_close(handle);

  if (err != ESP_OK)
    return err;

  ESP_LOGI("ADN_NVS", "Loaded timestamp: %lld",
           (long long)ret_time);

  update_sys_time_from_long(ret_time);

  return err;
}


esp_err_t load_hardware_state(void *hws){
  uint8_t *hardware_state = (uint8_t *)hws;
  nvs_handle_t handle;
  size_t size = sizeof(*hardware_state);

  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);

  if (err != ESP_OK)
    return err;

  err = nvs_get_blob(handle, NVS_KEY_HWSTATE, hardware_state, &size);
  nvs_close(handle);

  return err;

}


esp_err_t store_hardware_state(void *hws){
  uint8_t *hardware_state = (uint8_t *)hws;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  if(err != ESP_OK)
    return err;

  err = nvs_set_blob(handle, NVS_KEY_HWSTATE, hardware_state, sizeof(*hardware_state));
  if(err == ESP_OK)
    err = nvs_commit(handle);

  nvs_close(handle);

  return err;
}


esp_err_t load_device_name(void *name){
  char *device_name = (char *)name;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
  uint size = BLE_MAX_DEVNAME_LEN; //get blob wants a pointer for some reason

  if(err != ESP_OK)
    return err;

  err = nvs_get_blob(handle, NVS_KEY_DEVNAME, name, &size);
  nvs_close(handle);

  return err;
}

esp_err_t store_device_name(void *name){
  char *device_name = (char *)name;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  if(err != ESP_OK)
    return err;

  err = nvs_set_blob(handle, NVS_KEY_DEVNAME, name, BLE_MAX_DEVNAME_LEN);
  if(err == ESP_OK)
    err = nvs_commit(handle);

  nvs_close(handle);

  return err;
}


//#define NVS_KEY_SW_VER "sw_ver"
//#define NVS_KEY_BOARD_VER "brd_ver"
//#define NVS_KEY_BATCH_VER "batch_ver"

esp_err_t load_versions(void *p_ctx){
  program_context *ctx = (program_context *)p_ctx;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
  size_t size = sizeof(version);

  if(err != ESP_OK)
    return err;


  //goto's work here, bite me
  if((err = nvs_get_blob(handle, NVS_KEY_SW_VER, ctx->software_ver, &size)) != ESP_OK)
    goto early_exit_err;

  if((err = nvs_get_blob(handle, NVS_KEY_BOARD_VER, ctx->board_ver, &size)) != ESP_OK)
    goto early_exit_err;

  err = nvs_get_blob(handle, NVS_KEY_BATCH_VER, ctx->batch_num, &size);

 early_exit_err:
  nvs_close(handle);
  return err;
}


esp_err_t store_versions(void *p_ctx){
  program_context *ctx = (program_context *)p_ctx;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  if(err != ESP_OK)
    return err;

  if((err = nvs_set_blob(handle, NVS_KEY_SW_VER, ctx->software_ver, sizeof(version))) != ESP_OK)
    goto early_exit_err;

  if((err = nvs_set_blob(handle, NVS_KEY_BOARD_VER, ctx->board_ver, sizeof(version))) != ESP_OK)
    goto early_exit_err;

  if((err = nvs_set_blob(handle, NVS_KEY_BATCH_VER, ctx->batch_num, sizeof(version))) != ESP_OK )
    goto early_exit_err;
  
  err = nvs_commit(handle);

 early_exit_err:
  nvs_close(handle);
  return err;


}

esp_err_t load_total_dosed(void *dosed){
  double *dosed_amount = (double *)dosed;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
  size_t size = sizeof(double);

  if(err != ESP_OK)
    return err;

  err = nvs_get_blob(handle, NVS_KEY_TOTAL_DOSED, dosed_amount, &size);
  nvs_close(handle);

  return err;
}

esp_err_t store_total_dosed(void *dosed){
  double *dosed_amount = (double *)dosed;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

  if(err != ESP_OK)
    return err;

  err = nvs_set_blob(handle, NVS_KEY_TOTAL_DOSED, dosed_amount, sizeof(double));
  if(err == ESP_OK)
    err = nvs_commit(handle);

  nvs_close(handle);

  return err;
}
