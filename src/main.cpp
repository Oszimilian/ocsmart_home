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
#include "tui.h"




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

// The LEDs follow the order of the outputs from left to right, not the labels
// in the schematic. V74 is left out, its pin PF2 does not exist on the STM32H755ZI.
Output outputs[] = {
	Output(PIN('E', 13), PIN('C', 12), &mymqtt, "Q1"),   // V64
	Output(PIN('E', 11), PIN('D', 2), &mymqtt, "Q2"),    // V66
	Output(PIN('E', 14), PIN('F', 6), &mymqtt, "Q3"),    // V76
	Output(PIN('E', 9), PIN('F', 7), &mymqtt, "Q4"),     // V75
	Output(PIN('D', 15), PIN('A', 15), &mymqtt, "Q5"),   // V72
	Output(PIN('D', 14), PIN('A', 4), &mymqtt, "Q6"),    // V71
	Output(PIN('D', 12), PIN('E', 2), &mymqtt, "Q7"),    // V70
	Output(PIN('D', 13), PIN('E', 3), &mymqtt, "Q8"),    // V68
	Output(PIN('A', 3), PIN('E', 4), &mymqtt, "Q9"),     // V69
	Output(PIN('B', 3), PIN('E', 5), &mymqtt, "Q10"),    // V67
	Output(PIN('C', 8), PIN('F', 8), &mymqtt, "Q11"),    // V65
	Output(PIN('B', 10), PIN('D', 1), &mymqtt, "Q12"),   // V62
};

#define OUTPUT_MAX_PWM 80
#define CHAIN_MAX_PWM 100

static Channel output_channel(pin_t led, const char *name, const char *led_name, int number) {
	Output *output = &outputs[number - 1];
	return {
		led, name, led_name, OUTPUT_MAX_PWM,
		[output](int value) { output->set(value); },
		[output]() { return output->get(); }
	};
}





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


	
	
	Chain chain(
		Output(PIN('C', 6), PIN('Z', 0), NULL, "PMWA"),
		Output(PIN('A', 5), PIN('Z', 0), NULL, "PMWB"),
		&mymqtt,
		"CHAIN",
		CHAIN_MAX_PWM,
		PIN('B', 0),
		Output(PIN('Z', 0), PIN('Z', 0), &mymqtt, "OC")
	);

	// Sorted by the position of the LEDs on the front, from left to right
	Channel channels[] = {
		{
			PIN('C', 10), "Motorbr.", "V77", CHAIN_MAX_PWM,
			[&chain](int value) { chain.set(value); },
			[&chain]() { return chain.get(); }
		},
		output_channel(PIN('C', 12), "Q1", "V64", 1),
		output_channel(PIN('D', 2), "Q2", "V66", 2),
		output_channel(PIN('F', 6), "Q3", "V76", 3),
		output_channel(PIN('F', 7), "Q4", "V75", 4),
		output_channel(PIN('A', 15), "Q5", "V72", 5),
		output_channel(PIN('A', 4), "Q6", "V71", 6),
		output_channel(PIN('E', 2), "Q7", "V70", 7),
		output_channel(PIN('E', 3), "Q8", "V68", 8),
		output_channel(PIN('E', 4), "Q9", "V69", 9),
		output_channel(PIN('E', 5), "Q10", "V67", 10),
		output_channel(PIN('F', 8), "Q11", "V65", 11),
		output_channel(PIN('D', 1), "Q12", "V62", 12),
	};

	Cross right_cross(
		PIN('G', 10),
		PIN('D', 5),
		PIN('D', 3),
		PIN('D', 4),
		channels,
		SIZEOF_ARRAY(channels)
	);
	
	
	for (int i = 0; i < SIZEOF_ARRAY(outputs); i++) {
		HANDLE_INIT(outputs[i].init(OUTPUT_MAX_PWM));
	}
	HANDLE_INIT(right_cross.init());
	HANDLE_INIT(chain.init(CHAIN_MAX_PWM));


	auto all_on = [&chain]() {
		for (int i = 0; i < SIZEOF_ARRAY(outputs); i++) {
			outputs[i].set(60);
		}
		chain.set(30);
	};
	auto all_off = [&chain]() {
		for (int i = 0; i < SIZEOF_ARRAY(outputs); i++) {
			outputs[i].set(0);
		}
		chain.set(0);
	};

	OnOff onoff(
		&mymqtt,
		PIN('D', 6),
		PIN('D', 7),
		all_on,
		all_off
	);

	HANDLE_INIT(onoff.init());
	HANDLE_INIT(tui_start({&right_cross, &mymqtt, all_on, all_off}));

	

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

		
		right_cross.update();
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