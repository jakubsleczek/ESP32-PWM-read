#include "espnow_utility.h"
#include "pwm_read.h"




void app_main(void)
{
	// Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK( nvs_flash_erase() );
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK( ret );

    wifi_init();
    espnow_init();
	
	
	xTaskCreate(pwm_read_task, "pwm_read_task", CONFIG_ESP_MAIN_TASK_STACK_SIZE, NULL, 5, &pwm_read_task_handle);
	xTaskCreate(led_check_task, "led_check_task", CONFIG_ESP_MAIN_TASK_STACK_SIZE, NULL, 6, &led_check_task_handle);
	PWM_read_init();
}

