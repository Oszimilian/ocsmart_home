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
#include "chain.h"
#include "onoff.h"




void init_error(const char* func);

#define HANDLE_INIT(rc) if(rc != 0) init_error(__func__)
#define SIZEOF_ARRAY(arr) (int)(sizeof(arr) / sizeof(arr[0]))



K_THREAD_STACK_DEFINE(mqtt_thread_stack, 4096);
struct k_thread mqtt_thread;

K_THREAD_STACK_DEFINE(mqtt_client_thread_stack, 2048);
struct k_thread mqtt_client_thread;

K_THREAD_STACK_DEFINE(chain_stack, 2048);
struct k_thread chain_stack_thread;






MyMqtt mymqtt;


//PIN('D', 0)
//PIN('D', 1)

		//PIN('D', 6),  //R - R
		//PIN('D', 7),   //R - L
		//PIN('G', 11),    //L - U
		//PIN('G', 13),		//L - D

Output outputs[] = {
	Output(PIN('E', 13), PIN('F', 9), &mymqtt, "Q1"),
	Output(PIN('E', 11), PIN('C', 12), &mymqtt, "Q2"),
	Output(PIN('E', 14), PIN('F', 8), &mymqtt, "Q3"),
	Output(PIN('E', 9), PIN('D', 2), &mymqtt, "Q4"),
	Output(PIN('D', 15), PIN('E', 5), &mymqtt, "Q5"),
	//Output(PIN('D', 14), PIN('E', 3), &mymqtt, "Q6"),
	//Output(PIN('D', 12), PIN('E', 4), &mymqtt, "Q7"),
	//Output(PIN('D', 13), PIN('E', 2), &mymqtt, "Q8")
};





int main(void)
{

	
	


	wait_for_network();

	MyMqttBuilder(mymqtt)
		.set_broker("192.168.10.128", 1883)
		.set_client_id("siogw")
		.set_protocol_v5()
		.set_host_name("localhost")
		.set_connection_tries(10)
		.build();

	Cross left_cross(
		PIN('G', 12),
		PIN('G', 1),
		PIN('E', 6),
		PIN('G', 9),
		outputs,
		SIZEOF_ARRAY(outputs)
	);
	
	
	Chain chain(
		Output(PIN('C', 6), PIN('Z', 0), NULL, "PMWA"),
		Output(PIN('A', 5), PIN('Z', 0), NULL, "PMWB"),
		&mymqtt,
		"CHAIN",
		PIN('G', 10),
		PIN('D', 5),
		100,
		PIN('B', 0),
		Output(PIN('Z', 0), PIN('F', 7), &mymqtt, "OC")
	);
	
	
	for (int i = 0; i < SIZEOF_ARRAY(outputs); i++) {
		HANDLE_INIT(outputs[i].init(80));
	}
	HANDLE_INIT(left_cross.init());
	HANDLE_INIT(chain.init(100));


	OnOff onoff(
		&mymqtt,
		PIN('D', 6),  //R - R
		PIN('D', 7),   //R - L
		[&outputs, &chain]() {
			for (int i = 0; i < SIZEOF_ARRAY(outputs); i++) {
				outputs[i].set(60);
			}
			chain.set(30);
		},
		[&outputs, &chain]() {
			for (int i = 0; i < SIZEOF_ARRAY(outputs); i++) {
				outputs[i].set(0);
			}
			chain.set(0);
		}
	);

	HANDLE_INIT(onoff.init());

	

	/**
	 * Create thread which runs the mqtt_client
	 */
	
    k_tid_t mqtt_t_id = k_thread_create(&mqtt_thread,
										mqtt_thread_stack,
										K_THREAD_STACK_SIZEOF(mqtt_thread_stack),
										[](void *p1, void *p2, void *p3) {
											MyMqtt* self = static_cast<MyMqtt*>(p1);
											int ret = 0;
											if (self) {
												ret = self->runner();
											}

											while (true) {
												if (ret != 0) {
													LOG_ERR("Failed to run mqtt runner ");
												}
												k_sleep(K_MSEC(1000));
											}
										},
										&mymqtt,
										NULL,
										NULL,
										1,
										0,
										K_NO_WAIT);

	k_thread_name_set(mqtt_t_id, "MQTT Client");
	

	/**
	 * Create thread which runs the mqtt_client
	 */
	
    k_tid_t mqtt_client_id = k_thread_create(&mqtt_client_thread,
										mqtt_client_thread_stack,	
										K_THREAD_STACK_SIZEOF(mqtt_client_thread_stack),
										[](void *p1, void *p2, void *p3) {

											for (;;) {
												for (int i = 0; i < SIZEOF_ARRAY(outputs); i++) {
													outputs[i].update();
											
												}
												k_sleep(K_MSEC(1));
											}
										},
										NULL,
										NULL,
										NULL,
										6,
										0,
										K_NO_WAIT);

	k_thread_name_set(mqtt_client_id, "Client");


	
									
    k_tid_t chain_id = k_thread_create(&chain_stack_thread,
										chain_stack,	
										K_THREAD_STACK_SIZEOF(chain_stack),
										[](void *p1, void *p2, void *p3) {
											Chain* chain = static_cast<Chain*>(p1);

											for (;;) {
												chain->update();
												k_sleep(K_MSEC(1));
											}
										},
										&chain,
										NULL,
										NULL,
										6,
										0,
										K_NO_WAIT);

	k_thread_name_set(chain_id, "Chain");
							
										



	for(;;) {

		
		left_cross.update();
		onoff.update();
		
		k_sleep(K_MSEC(20));
		
	}

	return 0;
}

void init_error(const char* func) {
	for(;;) {
		LOG_ERR("INIT_ERROR: %s", func);
		k_sleep(K_MSEC(1000));

		
	}
}