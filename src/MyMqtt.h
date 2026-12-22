#ifndef _MQTT_H_
#define _MQTT_H_


#include <string>
#include <inttypes.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/mqtt.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <functional>
#include <zephyr/random/random.h>



#define MQTT_STRING_LEN 128
#define MQTT_MAX_SUBCRIBER 20
#define MQTT_MAX_PUBLISHER 20
#define MQTT_MSG_QUEUE_SIZE 20
#define MQTT_PAYLOAD_BUFFER_SIZE 256
#define MQTT_MAX_TLS_CRED_TAGS 5


#define MQTT_TRANSPORTTYPE_STR(type) \
    ((type == MQTT_TRANSPORT_SECURE) ? "MQTT_TRANSPORT_SECURE" : \
     (type == MQTT_TRANSPORT_NON_SECURE) ? "MQTT_TRANSPORT_NON_SECURE" : "UNKNOWN")

#define MQTT_PROTOCOL_STR(prot) \
    ((prot == MQTT_VERSION_5_0) ? "MQTT_VERSION_5_0" : \
      (prot == MQTT_VERSION_3_1_1) ? "MQTT_VERSION_3_1_1" : "UNKNOWN")

#define MQTT_VERIFY_STR(verif) \
    ((verif == TLS_PEER_VERIFY_REQUIRED) ? "TLS_PEER_VERIFY_REQUIRED" : \
     (verif == TLS_PEER_VERIFY_NONE) ? "TLS_PEER_VERIFY_NONE" : "UNKNOWN")




class MyMqttBuilder;
class MyMqtt;

enum class MqttState {
    Connecting,
    Connected,
    Waiting         // not connected, the next try follows
};

struct MqttStatus {
    MqttState state = MqttState::Connecting;
    uint32_t tries = 0;             // connection tries since the last success
    int last_error = 0;
    uint32_t received = 0;
    uint32_t sent = 0;
    char last_topic[32] = {};
    char last_payload[32] = {};
};

class MqttUtf8Container {
    /**
     * This is a container holding a mqtt string, because the
     * mqtt-context only holds a pointer to a mqtt string
     */
    public:
        MqttUtf8Container() = default;

        MqttUtf8Container(const char* str) {
            init(str);
        }

        int operator()(const char* str) {
            return init(str);
        }

        MqttUtf8Container& operator=(const MqttUtf8Container& other) {
            if (this == &other) {
                return *this;
            }

            this->init(other._str);

            return *this;
        }

    public:
        int init(const char* str) {
            int len = strlen(str);
            if (len <=  MQTT_STRING_LEN) {
                _valid = true;
                strcpy(_str, str);
                _utf8_str.utf8 = (uint8_t*)_str;
                _utf8_str.size = len;
                return 0;
            }
            return -1;
        }

        int assign_mqtt_utf8(struct mqtt_utf8* dest) {
            if (dest == NULL || _valid == false) return -1;
            memcpy(dest, &_utf8_str, sizeof(struct mqtt_utf8));
            return 0;
        }

        int assign_mqtt_utf8_ptr(struct mqtt_utf8** dest) {
            if (dest == NULL || _valid == false) return -1;
            *dest = &_utf8_str;
            return 0;
        }

        int assign_raw(const char** dest) {
            if (dest == NULL || _valid == false) return -1;
            *dest = _str;
        }

    private:
        char _str[MQTT_STRING_LEN] = {};
        struct mqtt_utf8 _utf8_str = {};
        bool _valid = false;
};

class MyMqttPublish;

struct MqttMsg {
    /**
     * This class holds a Mqtt-Message
     * Subscriber and Publisher, both must use the object for transmitting data
     */
    friend class MyMqttPublish;
    friend class MyMqtt;

    public:
        MqttMsg(uint64_t data);
        MqttMsg(uint8_t* data, int size);
        MqttMsg(char* str);
        MqttMsg();

    public:
        const uint8_t* get_payload() const;
        void set_len(int size);
        void print();
        void get(char** data, int* size) const;

    private:
        char payload[MQTT_PAYLOAD_BUFFER_SIZE];
        int len;
};



class MyMqttPublish {
    /**
     *  This class represenst a MqttPublisher.
     *  It is stored in the MqttClient Object and returned as a pointer when
     *  creating a publisher
     */
    friend class MyMqtt;

    private:
        MyMqtt* _obj;

    public:
        void publish(MqttMsg msg);

    private:
        MqttMsg _msg;
        mqtt_publish_param _param;
        MqttUtf8Container _topic = {};
};


class MyMqtt {
    friend MyMqttBuilder;


    public:
        /**
         * Userfunctions of the MQTT Client
         */
        MyMqtt();
        int connect();
        int add_subscriber(const char* topic, const std::function<int(const MqttMsg& msg)>& callback);
        MyMqttPublish* add_publisher(const char* topic);
        void show();
        int run();
        int runner();

        // Can be called from any thread
        void get_status(MqttStatus *status);
        const char *broker() const { return _broker_text; }

    private:
        /**
         * Functions for publishing messages
         */
        int handle_publish();

    private:
        /**
         * Functions for subscribing to messages
         */
        int add_subscribers();
        int read_payload(struct mqtt_client *c, size_t length);
        void callback_msg_reseived(struct mqtt_client *const client, const struct mqtt_evt *evt);
        void callback_pingresp(struct mqtt_client *const client, const struct mqtt_evt *evt);
        void callback_pubcomp(struct mqtt_client *const client, const struct mqtt_evt *evt);
        void callback_pubrec(struct mqtt_client *const client, const struct mqtt_evt *evt);
        void callback_puback(struct mqtt_client *const client, const struct mqtt_evt *evt);
        void callback_disconnect(struct mqtt_client *const client, const struct mqtt_evt *evt);
        void callback_connack(struct mqtt_client *const client, const struct mqtt_evt *evt);
        void callback(struct mqtt_client *const client, const struct mqtt_evt *evt);

    private:
        /**
         * Functions for holding the connection to the broker
         */
        int wait(int timeout);
        int process(int timeout);

    private:
        /**
         *  Variable holds the state of the connection
         */
        bool _connected = false;
        MqttStatus _status;
        void set_state(MqttState state);

    private:
        /**
         * Configurations
         */
        uint8_t _connection_tries = 10;
        bool _aliases_enabled = false;

    private:
        /**
         * Buffers for message transactions
         */
        uint8_t _rx_buffer[MQTT_PAYLOAD_BUFFER_SIZE] = {};
        uint8_t _tx_buffer[MQTT_PAYLOAD_BUFFER_SIZE] = {};
        uint8_t _payload_buffer[MQTT_PAYLOAD_BUFFER_SIZE] = {};

    private:
        /**
         *  TLS Tags
         */
        sec_tag_t _m_sec_tags[MQTT_MAX_TLS_CRED_TAGS] = {};
        uint8_t _m_sec_tags_insert_pos = 0;

    private:
        /**
         *  Configuration strings
         */
        struct MqttUtf8Container _client_id;
        struct MqttUtf8Container _pw;
        struct MqttUtf8Container _un;
        struct MqttUtf8Container _host_name;
        char _broker_ip[MQTT_STRING_LEN] = {};
        char _broker_text[24] = {};

    public:
        /**
         * Main client and broker configuration (used by the zephyr api and filled by the builder)
         */
        struct mqtt_client _client_ctx = {
            .user_name = NULL,
            .password = NULL
        };
        struct sockaddr_storage _broker = {};

    private:
        /**
         * Filedescriptor for the mqtt_client
         */
        struct zsock_pollfd _fds[1] = {};
        int _nfds;

    private:
        /**
         * Variables for storing the subscriber
         */
        int msg_id_offset = 1234;
        struct mqtt_topic _subcriber_topics[MQTT_MAX_SUBCRIBER] = {};
        char _subscriber_topic_names[MQTT_MAX_SUBCRIBER][MQTT_STRING_LEN] = {};
        std::function<int(const MqttMsg& msg)> _subscriber_callbacks[MQTT_MAX_SUBCRIBER] = {};
        int _subscriber_insert_pos = 0;

    private:
        /**
         * Variables for storing the publisher
         */
        MyMqttPublish _publisher[MQTT_MAX_PUBLISHER] = {};
        int _publisher_insert_pos = 0;

    private:
        struct k_thread _thread;
};

class MyMqttBuilder {
    /**
     * This class takes a uninitialised MqttClient and sets up the configuration
     */
    private:
        MyMqtt& _obj;

    public:
        MyMqttBuilder(MyMqtt& obj) : _obj(obj) {}

        MyMqttBuilder& set_broker(const char* ip, uint16_t port);
        MyMqttBuilder& set_client_id(const char* id);
        MyMqttBuilder& set_client_pw_un(const char* pw, const char* un);
        MyMqttBuilder& set_protocol_v5();
        MyMqttBuilder& set_protocol_v3();
        MyMqttBuilder& set_tls_verify();
        MyMqttBuilder& set_none_verify();
        MyMqttBuilder& set_host_name(const char* host_name);
        MyMqttBuilder& set_tls_cred_tag(uint8_t tag);
        MyMqttBuilder& set_sec_tag_psk();
        MyMqttBuilder& set_connection_tries(uint8_t tries);
        MyMqtt build();
};

#endif