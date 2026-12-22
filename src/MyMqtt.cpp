#include "MyMqtt.h"
#include "string.h"
#include "handle.h"


#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(mqtt, LOG_LEVEL_DBG);


K_THREAD_STACK_DEFINE(mymqtt_thread_stack, 8196);

K_MUTEX_DEFINE(mqtt_status_lock);

K_MSGQ_DEFINE(my_mqtt_publish_msg, sizeof(struct mqtt_publish_param), MQTT_MSG_QUEUE_SIZE, 4);


/***
 * @brief Abstraction Class for an MQTT-Client
 */
MyMqtt::MyMqtt() {
    mqtt_client_init(&_client_ctx);

    _client_ctx.user_data = this;

    _client_ctx.evt_cb = [](mqtt_client *client, const mqtt_evt *evt) {
        MyMqtt* self = reinterpret_cast<MyMqtt*>(client->user_data);
        if (self) {
            self->callback(client, evt);
        }
    };
}

/***
 * @brief Copies the state of the connection
 */
void MyMqtt::get_status(MqttStatus *status) {
    k_mutex_lock(&mqtt_status_lock, K_FOREVER);
    *status = _status;
    k_mutex_unlock(&mqtt_status_lock);
}

void MyMqtt::set_state(MqttState state) {
    k_mutex_lock(&mqtt_status_lock, K_FOREVER);
    _status.state = state;
    if (state == MqttState::Connected) {
        _status.tries = 0;
        _status.last_error = 0;
    }
    k_mutex_unlock(&mqtt_status_lock);
}

/***
 * @brief Publishes a MQTT message
 * @param msg MQTT message
 */
void MyMqttPublish::publish(MqttMsg msg) {
    _msg = msg;

    _param.message.topic.qos = MQTT_QOS_0_AT_MOST_ONCE;
    _param.message.payload.data = (uint8_t*)_msg.payload;
    _param.message.payload.len = _msg.len;
    _param.message_id = sys_rand16_get();
    _param.dup_flag = 0U;
    _param.retain_flag = 0U;
    k_msgq_put(&my_mqtt_publish_msg, &_param, K_NO_WAIT);
}

/***
 * @brief adds an publisher
 * @param topic topic name of the publisher
 * @return returns a pointer to the publisher Object or NULL if MQTT_MAX_PUBLISHER is reached
 */
MyMqttPublish* MyMqtt::add_publisher(const char *topic) {

    if (_publisher_insert_pos >= MQTT_MAX_PUBLISHER) {
        return NULL;
    }

    MyMqttPublish& tmp = _publisher[_publisher_insert_pos];

    tmp._obj = this;
    tmp._topic(topic);
    tmp._topic.assign_mqtt_utf8(&tmp._param.message.topic.topic);

    LOG_INF("Add Publisher(%d) = %s", _publisher_insert_pos, topic);

    return &_publisher[_publisher_insert_pos++];

}

/**
 * @brief adds an subscriber
 * @param topic topic name of the subscriber
 * @param callback callbackfunction (c++ lambda-function is required)
 * @param return returns 0 if action was successfull and -1 if a failure happend
 */
int MyMqtt::add_subscriber(const char *topic, const std::function<int (const MqttMsg& msg)>& callback) {
    int rc = 0;

    if(_subscriber_insert_pos >= MQTT_MAX_SUBCRIBER) {
        rc = -1;
        return rc;
    }

    _subscriber_callbacks[_subscriber_insert_pos] = std::move(callback);

    if (strlen(topic) >= MQTT_STRING_LEN) {
        rc = -1;
        return rc;
    }
    strcpy(_subscriber_topic_names[_subscriber_insert_pos], topic);

    _subcriber_topics[_subscriber_insert_pos] = {
        .topic{
            .utf8 = (uint8_t*) _subscriber_topic_names[_subscriber_insert_pos],
            .size = strlen(_subscriber_topic_names[_subscriber_insert_pos])
        },
        .qos = MQTT_QOS_1_AT_LEAST_ONCE
    };

    LOG_INF("Add Subscriber(%d) = %s", _subscriber_insert_pos, topic);

    _subscriber_insert_pos++;

    return rc;
}

/**
 * @brief finally adds all subscribers to backend after connection
 */
int MyMqtt::add_subscribers() {
    int ret = 0;
    const struct mqtt_subscription_list subscription_list = {
		.list = _subcriber_topics,
		.list_count = _subscriber_insert_pos,
		.message_id = 1234
	};


    ret = mqtt_subscribe(&_client_ctx, &subscription_list);

    return ret;
}

/***
 * @brief reads the payload from the mqtt-event api
 * @param c mqtt-client
 * @param length max lengh of the input buffer
 * @return returns 0 if it was successfull. Negative number if a failure happend and positiv number if message was to long
 */
int MyMqtt::read_payload(mqtt_client *c, size_t length) {
	int ret;
	int err = 0;

	if (length > sizeof(_payload_buffer)) {
		err = -EMSGSIZE;
	}

	while (length > sizeof(_payload_buffer)) {
		ret = mqtt_read_publish_payload_blocking(   c,
                                                    _payload_buffer,
                                                    (length - sizeof(_payload_buffer)));
		if (ret == 0) {
			return -EIO;
		} else if (ret < 0) {
			return ret;
		}

		length -= ret;
	}

	ret = mqtt_readall_publish_payload( c,
                                        _payload_buffer,
                                        length);
	if (ret) {
		return ret;
	}

	return err;
}


/***
 * @brief callback for receiving a message
 * @param client mqtt-client
 * @param evt mqtt-event
 */
void MyMqtt::callback_msg_reseived(mqtt_client *client, const mqtt_evt *evt) {
    int err;
    const struct mqtt_publish_param *p = &evt->param.publish;

    LOG_INF("MQTT PUBLISH result=%d len=%d \n", evt->result, p->message.payload.len);

    err = read_payload(client, p->message.payload.len);

    if (p->message.topic.qos == MQTT_QOS_1_AT_LEAST_ONCE) {
        const struct mqtt_puback_param ack = {
            .message_id = p->message_id
        };

        mqtt_publish_qos1_ack(client, &ack);
    }

    if (err < 0) {
        return;
    }

    // Neither the topic nor the payload is terminated in the receive buffer
    const char *topic = (const char*)p->message.topic.topic.utf8;
    size_t topic_len = p->message.topic.topic.size;
    int payload_len = p->message.payload.len;

    k_mutex_lock(&mqtt_status_lock, K_FOREVER);
    _status.received++;
    snprintf(_status.last_topic, sizeof(_status.last_topic), "%.*s", (int)topic_len, topic);
    snprintf(_status.last_payload, sizeof(_status.last_payload), "%.*s", payload_len, (char*)_payload_buffer);
    k_mutex_unlock(&mqtt_status_lock);

    for (int i = 0; i < _subscriber_insert_pos; i++) {
        if (strlen(_subscriber_topic_names[i]) == topic_len &&
            memcmp(topic, _subscriber_topic_names[i], topic_len) == 0) {
            MqttMsg msg(_payload_buffer, p->message.payload.len);
            _subscriber_callbacks[i](msg);
        }
    }
}

void MyMqtt::callback_pingresp(mqtt_client *client, const mqtt_evt *evt) {
    return;
}


void MyMqtt::callback_pubcomp(mqtt_client *client, const mqtt_evt *evt) {
    if (evt->result != 0) {
        LOG_ERR("MQTT PUBCOMP error %d", evt->result);
        return;
    }

    LOG_INF("PUBCOMP packet id: %u \n", evt->param.pubcomp.message_id);
}

void MyMqtt::callback_pubrec(mqtt_client *client, const mqtt_evt *evt) {
    if (evt->result != 0) {
        LOG_ERR("MQTT PUBREC error %d", evt->result);
        return;
    }

    LOG_INF("PUBREC packet id: %u \n", evt->param.pubrec.message_id);

    const struct mqtt_pubrel_param rel_param = {
        .message_id = evt->param.pubrec.message_id
    };

    int err = mqtt_publish_qos2_release(client, &rel_param);
    if (err != 0) {
        LOG_ERR("Failed to send MQTT PUBREL: %d", err);
    }

}

void MyMqtt::callback_puback(mqtt_client *client, const mqtt_evt *evt) {
    if (evt->result != 0) {
        LOG_ERR("MQTT PUBACK error %d", evt->result);
        return;
    }

    LOG_INF("PUBACK packet id: %u \n", evt->param.puback.message_id);
}

/***
 * @brief callback for disconnecting from a broker
 * @param client mqtt-client
 * @param evt mqtt-event
 */
void MyMqtt::callback_disconnect(mqtt_client *client, const mqtt_evt *evt) {
    LOG_INF("MQTT client disconnected %d \n", evt->result);
    _aliases_enabled = false;
    _nfds = 0;
}

/***
 * @brief callback for connecting to a broker
 * @param client mqtt-client
 * @param evt mqtt-event
 */
void MyMqtt::callback_connack(mqtt_client *client, const mqtt_evt *evt) {
    if (evt->result != 0) {
        LOG_ERR("MQTT connect failed %d", evt->result);
        return;
    }

    _connected = true;
    LOG_INF("MQTT client connected! \n");


    if (evt->param.connack.prop.rx.has_topic_alias_maximum &&
        evt->param.connack.prop.topic_alias_maximum > 0) {
        LOG_INF("Topic aliases allowed by the broker, max %u. \n",
            evt->param.connack.prop.topic_alias_maximum);

        _aliases_enabled = true;
    } else {
        LOG_INF("Topic aliases disallowed by the broker. \n");
    }
}

/***
 * @brief mqtt-callbackfunction. It distributes the callback type
 * @param client mqtt-client
 * @param evt mqtt-event
 */
void MyMqtt::callback(mqtt_client *client, const mqtt_evt *evt) {
    switch (evt->type) {
        case MQTT_EVT_CONNACK:      callback_connack(client, evt);      break;
        case MQTT_EVT_DISCONNECT:   callback_disconnect(client, evt);   break;
        case MQTT_EVT_PUBACK:       callback_puback(client, evt);       break;
        case MQTT_EVT_PUBREC:       callback_pubrec(client, evt);       break;
        case MQTT_EVT_PUBCOMP:      callback_pubcomp(client, evt);      break;
        case MQTT_EVT_PINGRESP:     callback_pingresp(client, evt);     break;
        case MQTT_EVT_PUBLISH:      callback_msg_reseived(client, evt); break;
        default: break;
    }
}

/***
 * @brief polls a socket
 * @param timeout max-poll time
 * @return returns 0 for success
 */
int MyMqtt::wait(int timeout) {
	int ret = 0;

	if (_nfds > 0) {
		ret = zsock_poll(_fds, _nfds, timeout);
		if (ret < 0) {
			LOG_ERR("poll error: %d", errno);
		}
	}

	return ret;
}

/***
 * @brief tries to connect to a broker
 * @return returns 0 in case of success
 */
int MyMqtt::connect() {
    int rc = 0;

    for (uint8_t i = 0; i < _connection_tries; i++) {
        if (_connected == true) {
            rc = 0;
            break;
        }

        rc = mqtt_connect(&_client_ctx);

        k_mutex_lock(&mqtt_status_lock, K_FOREVER);
        _status.tries++;
        _status.last_error = rc;
        k_mutex_unlock(&mqtt_status_lock);

        if (rc != 0) {
            LOG_INF("mqtt_connect: %d", rc);
            k_sleep(K_MSEC(500));
            continue;
        }


        // preparing file descriptor
        if (_client_ctx.transport.type == MQTT_TRANSPORT_SECURE) {
            _fds[0].fd = _client_ctx.transport.tls.sock;
        } else {
            _fds[0].fd = _client_ctx.transport.tcp.sock;
        }
        _fds[0].events = ZSOCK_POLLIN;
        _nfds = 1;

		if (wait(2000)) {
			mqtt_input(&_client_ctx);
		}

        if (_connected == false) {
            mqtt_abort(&_client_ctx);
        }
    }

    if (_connected == true) {
        rc = 0;
    } else {
        rc = -1;
    }

    return rc;
}

/***
 * @brief shows the configuration of the client
 */
void MyMqtt::show() {

    {
        struct sockaddr_in *broker4 = (struct sockaddr_in *)&_broker;

        LOG_INF("BROKER IP: %s ", _broker_ip);

        LOG_INF("BROKER PORT: %d ", broker4->sin_port);
    }



    LOG_INF("TRANSPORT: %s ", MQTT_TRANSPORTTYPE_STR(_client_ctx.transport.type));

    LOG_INF("CLIENT_ID: %s ", (char*)_client_ctx.client_id.utf8);

    if (_client_ctx.password != NULL) {
        LOG_INF("CLIENT_PW: %s ", (char*)_client_ctx.password->utf8);
    } else {
        LOG_INF("CLIENT_PW: NULL ");
    }

    if (_client_ctx.user_name != NULL) {
        LOG_INF("CLIENT_UN: %s ", (char*)_client_ctx.user_name->utf8);
    } else {
        LOG_INF("CLIENT_UN: NULL ");
    }

    LOG_INF("PROTOCOL: %s ", MQTT_PROTOCOL_STR(_client_ctx.protocol_version));

    LOG_INF("VERIF: %s ", MQTT_VERIFY_STR(_client_ctx.transport.tls.config.peer_verify));

    LOG_INF("HOST: %s ", _client_ctx.transport.tls.config.hostname);

    LOG_INF("SEC TAGS: ");
    for (uint8_t i = 0; i < _client_ctx.transport.tls.config.sec_tag_count; i++) {
        LOG_INF("-> %d ", _client_ctx.transport.tls.config.sec_tag_list[i]);
    }

    LOG_INF("CONNECTION TRIES: %d ", _connection_tries);
}


/**
 * @brief Init of broker
 * @param ip string containing a ipv4 address
 * @param port port number of the broker (8883 in our case)
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_broker(const char *ip, uint16_t port) {
    struct sockaddr_in *broker4 = (struct sockaddr_in *)&_obj._broker;
    if (strlen(ip) >= MQTT_STRING_LEN) {
        return *this;
    }
    strcpy(_obj._broker_ip, ip);
    snprintf(_obj._broker_text, sizeof(_obj._broker_text), "%s:%u", ip, port);
    broker4->sin_family = AF_INET;
    broker4->sin_port = htons(port);
    inet_pton(AF_INET, _obj._broker_ip, &broker4->sin_addr);
    _obj._client_ctx.broker = &_obj._broker;
    return *this;
}

/***
 * @brief Init of the client
 * @param id string containing the name of the client
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_client_id(const char* id) {
    _obj._client_id(id);
    _obj._client_id.assign_mqtt_utf8(&_obj._client_ctx.client_id);
    return *this;
}

/***
 * @brief Init of the client
 * @param pw password of the broker as a string
 * @param un username of the broker as a string
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_client_pw_un(const char* pw, const char* un) {
    _obj._pw(pw);
    _obj._pw.assign_mqtt_utf8_ptr(&_obj._client_ctx.password);

    _obj._un(un);
    _obj._un.assign_mqtt_utf8_ptr(&_obj._client_ctx.user_name);

   return *this;
}

/***
 * @brief Enable MQTTV5
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_protocol_v5() {
    _obj._client_ctx.protocol_version = MQTT_VERSION_5_0;
    return *this;
}

/***
 * @brief Enable MQTTV3
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_protocol_v3() {
    _obj._client_ctx.protocol_version = MQTT_VERSION_3_1_1;
    return *this;
}

/***
 * @brief Enable TLS
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_tls_verify() {
    _obj._client_ctx.transport.type = MQTT_TRANSPORT_SECURE;
    _obj._client_ctx.transport.tls.config.peer_verify = TLS_PEER_VERIFY_REQUIRED;
    _obj._client_ctx.transport.tls.config.cipher_list = NULL;
    return *this;
}

/***
 * @brief Disable TLS
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_none_verify() {
    _obj._client_ctx.transport.type = MQTT_TRANSPORT_NON_SECURE;
    _obj._client_ctx.transport.tls.config.peer_verify = TLS_PEER_VERIFY_NONE;
    return *this;
}

/***
 * @brief Init Hostname
 * @param host_name name of the host
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_host_name(const char *host_name) {
    _obj._host_name(host_name);
    _obj._host_name.assign_raw(&_obj._client_ctx.transport.tls.config.hostname);
    return *this;
}

/***
 * @brief Sets the tls credential which should be used by mqtt - Multible credentials are allowed
 * @param tag tag number - the tag used by tls_credential_add
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_tls_cred_tag(uint8_t tag) {
    if (_obj._m_sec_tags_insert_pos >= MQTT_MAX_TLS_CRED_TAGS) {
        return *this;
    }
    _obj._m_sec_tags[_obj._m_sec_tags_insert_pos++] = tag;
    _obj._client_ctx.transport.tls.config.sec_tag_list = _obj._m_sec_tags;
    _obj._client_ctx.transport.tls.config.sec_tag_count = _obj._m_sec_tags_insert_pos;
    return *this;
}

/***
 * @brief Set connection tries
 * @param tries max amount of tries
 * @returns returns the builderobject its self
 */
MyMqttBuilder &MyMqttBuilder::set_connection_tries(uint8_t tries) {
    _obj._connection_tries = tries;
    return *this;
}

/***
 * @brief Build the Mqtt Client
 * @param tries max amount of tries
 * @returns returns the builderobject its self
 */
MyMqtt MyMqttBuilder::build() {
    _obj._client_ctx.rx_buf = _obj._rx_buffer;
    _obj._client_ctx.rx_buf_size = sizeof(_obj._rx_buffer);

    _obj._client_ctx.tx_buf = _obj._tx_buffer;
    _obj._client_ctx.tx_buf_size = sizeof(_obj._tx_buffer);

    return std::move(_obj);
}

/***
 * @brief Process the mqtt client
 * @param timeout for polling the socket (filedescriptor)
 */
int MyMqtt::process(int timeout) {
	int64_t remaining = timeout;
	int64_t start_time = k_uptime_get();
	int rc;

	while (remaining > 0 && _connected) {
		if (wait(remaining)) {
			rc = mqtt_input(&_client_ctx);
			if (rc != 0) {
				LOG_INF("mqtt_input: %d", rc);
				return rc;
			}
		}

		rc = mqtt_live(&_client_ctx);
		if (rc != 0 && rc != -EAGAIN) {
			LOG_INF("mqtt_live: %d", rc);
			return rc;
		}

		else if (rc == 0) {
			rc = mqtt_input(&_client_ctx);
			if (rc != 0) {
				LOG_INF("mqtt_input: %d", rc);
				return rc;
			}
		}

		remaining = timeout + start_time - k_uptime_get();
	}

	return 0;
}



/***
 * @brief Runs the client in a local thread - Not working for some reason at the moment
 */
int MyMqtt::run() {
    k_thread_create(    &_thread,
                        mymqtt_thread_stack,
                        K_THREAD_STACK_SIZEOF(mymqtt_thread_stack),
                        [](void *p1, void *p2, void *p3) {
                            MyMqtt* self = static_cast<MyMqtt*>(p1);
                            printf("hie2r \n");
                            k_sleep(K_MSEC(3000));
                            if (self) {
                                self->runner();
                            }
                        },
                        this,
                        NULL,
                        NULL,
                        5,
                        0,
                        K_NO_WAIT);
}

/***
 * @brief handles the asynchron publish messages - Means reading the message queues
 * @return returns 0 if success
 */
int MyMqtt::handle_publish() {
    int rc = 0;
    struct mqtt_publish_param param;
    for (int i = 0; i < MQTT_MSG_QUEUE_SIZE; i++) {
        if (k_msgq_get(&my_mqtt_publish_msg, &param, K_NO_WAIT ) != 0) {
            break;
        }

        rc = mqtt_publish(&_client_ctx, &param);
        if (rc == 0) {
            k_mutex_lock(&mqtt_status_lock, K_FOREVER);
            _status.sent++;
            k_mutex_unlock(&mqtt_status_lock);
        }
    }
    return rc;
}

/***
 * @brief Main runner function
 */
int MyMqtt::runner() {
    int rc = 0;
    while(1) {
        
        set_state(MqttState::Connecting);
        rc = connect();
        if (rc != 0) {
            // The broker may be started later, so never give up
            set_state(MqttState::Waiting);
            LOG_WRN("Broker not reachable, next try in 5 s");
            k_sleep(K_MSEC(5000));
            continue;
        }
        set_state(MqttState::Connected);

        rc = add_subscribers();
        if (rc != 0) {
            LOG_ERR("Failed to subscribe: %d", rc);
        }

        for (int i = 0; rc == 0 && i < 5000; i++) {
            if (_connected == false) {
                rc = -1;
                break;
            }

            rc = mqtt_ping(&_client_ctx);
            if (rc < 0) {
                LOG_ERR("PING Failed");
                break;
            }


            rc = process(20);
            if (rc < 0) {
                LOG_ERR("PROCESS Failed");
                break;
            }

            rc = handle_publish();
            if (rc < 0) {
                LOG_ERR("Faild to publish");
                break;
            }


            k_sleep(K_MSEC(100));
        }

        _connected = false;
        set_state(MqttState::Waiting);
        rc = mqtt_disconnect(&_client_ctx, NULL);
        LOG_INF("Client disconnected!");

        k_sleep(K_MSEC(5000));
    }

    return rc = 0;
}


MqttMsg::MqttMsg(uint64_t data) {
    len = snprintf((char*)payload, MQTT_PAYLOAD_BUFFER_SIZE, "%lld", data);
}

/**
 * @brief MQTT Message constructor for data
 */
MqttMsg::MqttMsg(uint8_t *data, int size) {
    if (size < MQTT_PAYLOAD_BUFFER_SIZE) {
        memcpy(payload, data, size);
        payload[size] = '\0';
        len = size;
    }
}

/**
 * @brief MQTT Message constructor for strings
 */
MqttMsg::MqttMsg(char *str) {
    int size = strlen(str);
    if (size < MQTT_PAYLOAD_BUFFER_SIZE) {

        memcpy(payload, str, size+1);
        len = size+1;
    }
}

MqttMsg::MqttMsg() {

}

/***
 * @return returns pointer to the payload
 */
const uint8_t *MqttMsg::get_payload() const {
    return (uint8_t*)payload;
}

/***
 * @param size sets the len of the payload
 */
void MqttMsg::set_len(int size) {
    if (size < MQTT_PAYLOAD_BUFFER_SIZE) {
        len = size;
    }
}

void MqttMsg::get(char** data, int* size) const{
    *data = const_cast<char*>(payload);
    *size = len;
}

/***
 * @brief prints the payload
 */
void MqttMsg::print() {
    for (int i = 0; i < len; i++) {
        printf("%x ", payload[i]);
        if ((i % 7) == 0 && i != 0) {
            printf("\n");
        }
    }
}