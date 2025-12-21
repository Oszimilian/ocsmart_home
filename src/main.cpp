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
#include "output.h"
#include "cross.h"




void init_error(const char* func);
#define HANDLE_INIT(rc) if(rc != 0) init_error(__func__)



K_THREAD_STACK_DEFINE(mqtt_thread_stack, 2048);
struct k_thread mqtt_thread;








MyMqtt mymqtt;

Output outputs[] = {
	Output(PIN('E', 13), PIN('D', 0), &mymqtt, "Q1"),
	Output(PIN('E', 11), PIN('D', 1), &mymqtt, "Q2")
};


Cross left_cross(
	PIN('G', 12),
	PIN('G', 1),
	PIN('G', 15),
	PIN('G', 9),
	outputs,
	sizeof(outputs) / sizeof(outputs[0])
);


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


	for (int i = 0; i < sizeof(outputs) / sizeof(outputs[0]); i++) {
		HANDLE_INIT(outputs[i].init());
	}

	left_cross.init();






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





	for(;;) {

		for (int i = 0; i < sizeof(outputs) / sizeof(outputs[0]); i++) {
			outputs[i].update();
		}
		left_cross.update();


		k_sleep(K_MSEC(500));
	}

	return 0;
}

void init_error(const char* func) {
	for(;;) {
		LOG_ERR("INIT_ERROR: %s", func);
		k_sleep(K_MSEC(1000));

		
	}
}