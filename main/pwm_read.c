/*
 * pwm_read.c
 *
 *  Created on: 21 sty 2026
 *      Author: itwl
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_private/esp_clk.h"
#include "driver/mcpwm_cap.h"
#include "driver/gpio.h"

#include "espnow_utility.h"

const static char *TAG = "PWM_READER";

#define PWM_GPIO  4
#define LED_GPIO  2

TaskHandle_t pwm_read_task_handle = NULL;
TaskHandle_t led_check_task_handle = NULL;

static bool pwm_callback(mcpwm_cap_channel_handle_t cap_chan, const mcpwm_capture_event_data_t *edata, void *user_data)
{
    static uint32_t cap_val_begin_of_sample = 0;
    static uint32_t cap_val_end_of_sample = 0;
    TaskHandle_t task_to_notify = (TaskHandle_t)user_data;
    BaseType_t high_task_wakeup = pdFALSE;

    //calculate the interval in the ISR,
    //so that the interval will be always correct even when capture_queue is not handled in time and overflow.
    if (edata->cap_edge == MCPWM_CAP_EDGE_POS) {
        // store the timestamp when pos edge is detected
        cap_val_begin_of_sample = edata->cap_value;
        cap_val_end_of_sample = cap_val_begin_of_sample;
    } else {
        cap_val_end_of_sample = edata->cap_value;
        uint32_t ticks = cap_val_end_of_sample - cap_val_begin_of_sample;

        // notify the task to calculate the distance
        xTaskNotifyFromISR(task_to_notify, ticks, eSetValueWithOverwrite, &high_task_wakeup);
    }

    return high_task_wakeup == pdTRUE;
}


void PWM_read_init(void){
	gpio_config_t io_conf = {
        .pin_bit_mask = 1ULL << LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
	
	
    ESP_LOGI(TAG, "Install capture timer");
    mcpwm_cap_timer_handle_t cap_timer = NULL;
    mcpwm_capture_timer_config_t cap_conf = {
        .clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT,
        .group_id = 0,
    };
    ESP_ERROR_CHECK(mcpwm_new_capture_timer(&cap_conf, &cap_timer));

    ESP_LOGI(TAG, "Install capture channel");
    mcpwm_cap_channel_handle_t cap_chan = NULL;
    mcpwm_capture_channel_config_t cap_ch_conf = {
        .gpio_num = PWM_GPIO,
        .prescale = 1,
        // capture on both edge
        .flags.neg_edge = true,
        .flags.pos_edge = true,
        // pull up internally
        .flags.pull_up = true,
    };
    ESP_ERROR_CHECK(mcpwm_new_capture_channel(cap_timer, &cap_ch_conf, &cap_chan));

    ESP_LOGI(TAG, "Register capture callback");
    //TaskHandle_t cur_task = xTaskGetCurrentTaskHandle();
    mcpwm_capture_event_callbacks_t cbs = {
        .on_cap = pwm_callback,
    };
    ESP_ERROR_CHECK(mcpwm_capture_channel_register_event_callbacks(cap_chan, &cbs, pwm_read_task_handle));

    ESP_LOGI(TAG, "Enable capture channel");
    ESP_ERROR_CHECK(mcpwm_capture_channel_enable(cap_chan));

    ESP_LOGI(TAG, "Enable and start capture timer");
    ESP_ERROR_CHECK(mcpwm_capture_timer_enable(cap_timer));
    ESP_ERROR_CHECK(mcpwm_capture_timer_start(cap_timer));
}


void pwm_read_task(void *arg){
	while (1) {
		uint32_t ticks;
        	// wait for echo done signal
        	if (xTaskNotifyWait(0x00, ULONG_MAX, &ticks, pdMS_TO_TICKS(1000)) == pdTRUE) {
            		uint32_t pulse_width_us = ticks * (1000000.0 / esp_clk_apb_freq()) - 1;
            		ESP_LOGI(TAG, "Measured us: %dus", pulse_width_us);
					xQueueSend(espnow_tx_queue, &pulse_width_us, 0);
        	}
        	//vTaskDelay(pdMS_TO_TICKS(500));
    	}
}

void led_check_task(void *arg){
	while (1) {
		uint32_t duty;
        	// wait for echo done signal
        	if (xTaskNotifyWait(0x00, ULONG_MAX, &duty, pdMS_TO_TICKS(1000)) == pdTRUE) {
            		if(duty >= 1800){
						gpio_set_level(LED_GPIO, 1);   // SET (HIGH)
            			//ESP_LOGI(TAG, "LED on");
            		}
            		else if(duty<1800){
						gpio_set_level(LED_GPIO, 0);   // RESET (LOW)
            			//ESP_LOGI(TAG, "LED off");      
            		}      		
        	}
        	//vTaskDelay(pdMS_TO_TICKS(1000));
    	}
}

