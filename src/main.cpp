#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(ocsmart, LOG_LEVEL_DBG);

#include <zephyr/device.h>



#include <inttypes.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <math.h>


#include "net_sample_common.h"



#include "MyMqtt.h"
#include "gpio.h"
#include "pwm.h"




void init_error(const char* func);
#define HANDLE_INIT(rc) if(rc != 0) init_error(__func__)



K_THREAD_STACK_DEFINE(mqtt_thread_stack, 2048);
struct k_thread mqtt_thread;








MyMqtt mymqtt;


int main(void)
{



	wait_for_network();




	/**
	 * Configure and build MQTTClient
	 */
	MyMqttBuilder(mymqtt)
		.set_broker("192.168.10.128", 1883)
		.set_client_id("siogw")
		.set_protocol_v5()
		.set_host_name("localhost")
		.set_connection_tries(10)
		.build();

	auto a = mymqtt.add_publisher("/pub/1");




	mymqtt.add_subscriber("/slider/test", [](const MqttMsg& msg) {
		
		int msg_value = 0;
		int len;
		char* payload;
		msg.get(&payload, &len);
		for (int i = 0; i < len; i++) {
			if (payload[i] >= '0' && payload[i] <= '9') {
				msg_value += pow(10, len - i - 1) * (uint8_t)(payload[i] - '0'); 
				
			}
		}

		printf("Value: %d \n", msg_value);

		return 0;
	});




	/**
	 * Create thread which runs the mqtt_client
	 */
    k_tid_t mqtt_t_id = k_thread_create(&mqtt_thread,
										mqtt_thread_stack,
										K_THREAD_STACK_SIZEOF(mqtt_thread_stack),
										[](void *p1, void *p2, void *p3) {
											MyMqtt* self = static_cast<MyMqtt*>(p1);
											k_sleep(K_MSEC(3000));
											if (self) {
												self->runner();
											}
										},
										&mymqtt,
										NULL,
										NULL,
										5,
										0,
										K_NO_WAIT);

	k_thread_name_set(mqtt_t_id, "MQTT Client");




	k_thread_name_set(mqtt_t_id, "MQTT Client");

	pin_t user_led = PIN('B', 0);
	HANDLE_INIT(gpio_init(user_led, OUTPUT));

	pin_t q9 = PIN('A', 3);
	HANDLE_INIT(pwm_init(q9, 1000));

	int b = 0;

	for(;;) {


		k_sleep(K_MSEC(1000));
		a->publish(MqttMsg(b++));
		gpio_write(user_led, GPIO_TOGGLE);

		pwm_write(q9, 300);
	}

	return 0;
}

void init_error(const char* func) {
	for(;;) {
		LOG_ERR("INIT_ERROR: %s", func);
		k_sleep(K_MSEC(1000));

		
	}
}