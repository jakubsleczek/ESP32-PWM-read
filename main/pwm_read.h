/*
 * pwm_read.h
 *
 *  Created on: 21 sty 2026
 *      Author: itwl
 */

#ifndef MAIN_PWM_READ_H_
#define MAIN_PWM_READ_H_

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern TaskHandle_t led_check_task_handle;
extern TaskHandle_t pwm_read_task_handle;

void PWM_read_init(void);
void pwm_read_task(void *arg);
void led_check_task(void *arg);


#endif /* MAIN_PWM_READ_H_ */
