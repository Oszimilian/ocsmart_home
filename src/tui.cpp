#include "tui.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_backend.h>
#include <zephyr/logging/log_output.h>
#include <zephyr/net/net_if.h>

extern "C" {
#include "otl_tui.h"
}

LOG_MODULE_REGISTER(tui, LOG_LEVEL_INF);

#define TUI_WIDTH 80
#define TUI_REFRESH_MS 50
#define TUI_REDRAW_AFTER_IDLE_MS 10000
#define TUI_MAX_ROWS 16
#define TUI_LOG_LINES 4
#define TUI_LOG_WIDTH 76
#define TUI_BAR_WIDTH 20

// Keys that arrive as escape sequences are passed on as one unused control code
#define KEY_UP '\x10'
#define KEY_DOWN '\x11'
#define KEY_RIGHT '\x12'
#define KEY_LEFT '\x13'
#define KEY_ESC '\x1b'
#define KEY_ENTER '\r'
#define KEY_BACKSPACE '\x7f'

static const struct device *const uart = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

K_THREAD_STACK_DEFINE(tui_stack, 4096);
static struct k_thread tui_thread;

/* ---------------------------------------------------------------------------
 * Log lines: the console belongs to the TUI, so it also shows the log
 * ------------------------------------------------------------------------- */

static struct k_spinlock log_lock;
static char log_lines[TUI_LOG_LINES][TUI_LOG_WIDTH + 1];
static uint32_t log_count;
static char log_line[TUI_LOG_WIDTH + 1];
static int log_line_len;
static bool log_panic;

static int log_out(uint8_t *data, size_t length, void *ctx) {
    for (size_t i = 0; i < length; i++) {
        if (log_panic) {
            uart_poll_out(uart, data[i]);
        } else if (data[i] >= ' ' && data[i] <= '~' && log_line_len < TUI_LOG_WIDTH) {
            log_line[log_line_len++] = data[i];
        }
    }
    return length;
}

static uint8_t log_out_buf[32];
LOG_OUTPUT_DEFINE(tui_log_output, log_out, log_out_buf, sizeof(log_out_buf));

static void log_process(const struct log_backend *const backend, union log_msg_generic *msg) {
    uint32_t flags = LOG_OUTPUT_FLAG_LEVEL | LOG_OUTPUT_FLAG_TIMESTAMP | LOG_OUTPUT_FLAG_FORMAT_TIMESTAMP;

    log_line_len = 0;
    log_output_msg_process(&tui_log_output, &msg->log,
                           log_panic ? flags : flags | LOG_OUTPUT_FLAG_CRLF_NONE);
    if (log_panic || log_line_len == 0) {
        return;
    }
    log_line[log_line_len] = '\0';

    k_spinlock_key_t key = k_spin_lock(&log_lock);
    memcpy(log_lines[log_count % TUI_LOG_LINES], log_line, sizeof(log_line));
    log_count++;
    k_spin_unlock(&log_lock, key);
}

// After a crash the log goes directly to the console below the TUI
static void log_enter_panic(const struct log_backend *const backend) {
    log_panic = true;
    for (const char *c = "\x1b[0m\x1b[24;1H\r\n"; *c != '\0'; c++) {
        uart_poll_out(uart, *c);
    }
}

static const struct log_backend_api log_api = {
    .process = log_process,
    .panic = log_enter_panic,
};
LOG_BACKEND_DEFINE(tui_log_backend, log_api, true);

/* ---------------------------------------------------------------------------
 * Serial interface for otl
 * ------------------------------------------------------------------------- */

K_MSGQ_DEFINE(tui_rx, 1, 64, 1);

static void uart_isr(const struct device *dev, void *user_data) {
    uint8_t c;
    while (uart_irq_update(dev) && uart_irq_rx_ready(dev)) {
        while (uart_fifo_read(dev, &c, 1) == 1) {
            k_msgq_put(&tui_rx, &c, K_NO_WAIT);
        }
    }
}

static void otl_tx(const char *data, uint32_t len) {
    for (uint32_t i = 0; i < len && !log_panic; i++) {
        uart_poll_out(uart, data[i]);
    }
}

static bool read_key(char *key) {
    static char previous = '\0';
    char c;

    if (k_msgq_get(&tui_rx, &c, K_NO_WAIT) != 0) {
        return false;
    }

    // Terminals send enter as CR, LF or CR LF
    bool second_half = (c == '\n' && previous == '\r');
    previous = c;
    if (second_half) {
        return read_key(key);
    }

    if (c == '\n') {
        c = KEY_ENTER;
    } else if (c == '\b') {
        c = KEY_BACKSPACE;
    } else if (c == '\x1b') {
        char next;
        if (k_msgq_get(&tui_rx, &next, K_MSEC(20)) == 0) {
            c = '\0';
            if (next == '[' || next == 'O') {
                // The sequence ends with the first letter or ~
                do {
                    if (k_msgq_get(&tui_rx, &next, K_MSEC(20)) != 0) {
                        break;
                    }
                } while (next < '@' || next > '~');

                switch (next) {
                    case 'A': c = KEY_UP; break;
                    case 'B': c = KEY_DOWN; break;
                    case 'C': c = KEY_RIGHT; break;
                    case 'D': c = KEY_LEFT; break;
                }
            }
        }
    } else if (c < ' ' && c != KEY_ENTER) {
        c = '\0';
    }

    *key = c;
    return true;
}

// otl only uses the last character it reads, so it gets one key per update
static char pending_key;
static bool key_pending;

static void otl_rx(char *data, uint32_t *len, uint32_t max_len) {
    *len = 0;
    if (key_pending && max_len > 0) {
        data[0] = pending_key;
        *len = 1;
        key_pending = false;
    }
}

/* ---------------------------------------------------------------------------
 * Screen
 * ------------------------------------------------------------------------- */

struct Label {
    OTL_TUI_WIDGET widget;
    OTL_TUI_COLOR foreground;
    OTL_TUI_COLOR background;
};

static TuiConfig cfg;
static OTL_TUI_HDL tui;
static bool out_of_memory;

static Label title, uptime, help;
static Label rows[TUI_MAX_ROWS];
static Label mqtt_state, mqtt_network, mqtt_try, mqtt_rx, mqtt_tx, mqtt_topic, mqtt_payload;
static Label logs[TUI_LOG_LINES];

// Value that is being typed, empty if there is none
static char entry[4];
static int entry_len;

static Label label(int x, int y, int width, OTL_TUI_COLOR foreground, const char *text = "") {
    Label l = {otl_widget_create(&tui, OTL_TUI_WIDGET_TEXT), foreground, OTL_TUI_COLOR_DEFAULT};
    if (l.widget == NULL) {
        out_of_memory = true;
        return l;
    }
    otl_widget_pos(l.widget, {x, y}, {x + width - 1, y});
    otl_widget_color_foreground(l.widget, foreground);
    otl_widget_ctl_list(l.widget, text, NULL);
    return l;
}

static void line(int x0, int y0, int x1, int y1, char c) {
    OTL_TUI_WIDGET w = otl_widget_create(&tui, OTL_TUI_WIDGET_LINE);
    if (w == NULL) {
        out_of_memory = true;
        return;
    }
    otl_widget_pos(w, {x0, y0}, {x1, y1});
    otl_widget_color_foreground(w, OTL_TUI_COLOR_BRIGHT_BLACK);
    otl_widget_ctl_list(w, c, NULL);
}

// Only touches the widget on a change, so nothing is sent for a still screen
static void colors(Label &l, OTL_TUI_COLOR foreground, OTL_TUI_COLOR background) {
    if (l.foreground != foreground) {
        l.foreground = foreground;
        otl_widget_color_foreground(l.widget, foreground);
    }
    if (l.background != background) {
        l.background = background;
        otl_widget_color_background(l.widget, background);
    }
}

static void print(Label &l, const char *format, ...) {
    char text[TUI_WIDTH + 1];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    otl_widget_ctl_list(l.widget, text, NULL);
}

static void build_screen() {
    title = label(0, 0, 66, OTL_TUI_COLOR_BLACK, "  OCSMART HOME  |  Krippe und Motorbruecke");
    uptime = label(66, 0, 14, OTL_TUI_COLOR_BLACK);
    colors(title, OTL_TUI_COLOR_BLACK, OTL_TUI_COLOR_CYAN);
    colors(uptime, OTL_TUI_COLOR_BLACK, OTL_TUI_COLOR_CYAN);

    label(2, 2, 44, OTL_TUI_COLOR_BRIGHT_CYAN, "Ausgang      LED   PWM");
    for (int i = 0; i < cfg.cross->size() && i < TUI_MAX_ROWS; i++) {
        rows[i] = label(0, 3 + i, 46, OTL_TUI_COLOR_WHITE);
    }

    line(47, 2, 47, 15, '|');
    label(50, 2, 28, OTL_TUI_COLOR_BRIGHT_CYAN, "MQTT");
    mqtt_state = label(50, 3, 28, OTL_TUI_COLOR_WHITE);
    label(50, 5, 9, OTL_TUI_COLOR_BRIGHT_BLACK, "Broker");
    label(59, 5, 21, OTL_TUI_COLOR_WHITE, cfg.mqtt->broker());
    label(50, 6, 9, OTL_TUI_COLOR_BRIGHT_BLACK, "Netzwerk");
    mqtt_network = label(59, 6, 21, OTL_TUI_COLOR_WHITE);
    label(50, 7, 9, OTL_TUI_COLOR_BRIGHT_BLACK, "Versuche");
    mqtt_try = label(59, 7, 21, OTL_TUI_COLOR_WHITE);
    label(50, 8, 9, OTL_TUI_COLOR_BRIGHT_BLACK, "Empfang");
    mqtt_rx = label(59, 8, 21, OTL_TUI_COLOR_WHITE);
    label(50, 9, 9, OTL_TUI_COLOR_BRIGHT_BLACK, "Gesendet");
    mqtt_tx = label(59, 9, 21, OTL_TUI_COLOR_WHITE);
    label(50, 11, 28, OTL_TUI_COLOR_BRIGHT_BLACK, "Letzte Nachricht");
    mqtt_topic = label(50, 12, 29, OTL_TUI_COLOR_WHITE);
    mqtt_payload = label(50, 13, 29, OTL_TUI_COLOR_BRIGHT_WHITE);

    line(0, 17, 79, 17, '-');
    label(2, 17, 5, OTL_TUI_COLOR_BRIGHT_CYAN, " Log ");
    for (int i = 0; i < TUI_LOG_LINES; i++) {
        logs[i] = label(2, 18 + i, TUI_LOG_WIDTH, OTL_TUI_COLOR_BRIGHT_BLACK);
    }

    // The last column stays free, some terminals would scroll otherwise
    help = label(0, 23, 79, OTL_TUI_COLOR_BLACK);
    colors(help, OTL_TUI_COLOR_BLACK, OTL_TUI_COLOR_CYAN);
}

static void refresh_outputs() {
    int pos = cfg.cross->position();
    bool dimming = cfg.cross->state() == State::Selected;

    for (int i = 0; i < cfg.cross->size() && i < TUI_MAX_ROWS; i++) {
        const Channel &channel = cfg.cross->channel(i);
        int value = channel.get();
        int filled = MIN(value, 100) * TUI_BAR_WIDTH / 100;
        char bar[TUI_BAR_WIDTH + 1];
        char number[8];

        memset(bar, '-', TUI_BAR_WIDTH);
        memset(bar, '#', filled);
        bar[TUI_BAR_WIDTH] = '\0';

        if (i == pos && entry_len > 0) {
            snprintf(number, sizeof(number), "%s_", entry);
        } else {
            snprintf(number, sizeof(number), "%d%%", value);
        }
        print(rows[i], "%c %-11s  %-4s  %s %4s", i == pos ? '>' : ' ',
              channel.name, channel.led_name, bar, number);

        if (i == pos && dimming) {
            colors(rows[i], OTL_TUI_COLOR_BLACK, OTL_TUI_COLOR_YELLOW);
        } else if (i == pos) {
            colors(rows[i], OTL_TUI_COLOR_BLACK, OTL_TUI_COLOR_WHITE);
        } else {
            colors(rows[i], value > 0 ? OTL_TUI_COLOR_BRIGHT_GREEN : OTL_TUI_COLOR_WHITE,
                   OTL_TUI_COLOR_DEFAULT);
        }
    }

    if (dimming) {
        print(help, " Hoch/Runter +-10   0-9 Wert, Enter setzt (max %d)   Esc/Links zurueck",
              cfg.cross->channel(pos).max);
    } else {
        print(help, " Hoch/Runter waehlen   Enter/Rechts dimmen   e alles ein   a alles aus   r neu");
    }
}

static void refresh_mqtt() {
    MqttStatus status;
    cfg.mqtt->get_status(&status);

    switch (status.state) {
        case MqttState::Connected:
            print(mqtt_state, "[*] verbunden");
            colors(mqtt_state, OTL_TUI_COLOR_BRIGHT_GREEN, OTL_TUI_COLOR_DEFAULT);
            break;
        case MqttState::Connecting:
            print(mqtt_state, "[~] verbindet ...");
            colors(mqtt_state, OTL_TUI_COLOR_BRIGHT_YELLOW, OTL_TUI_COLOR_DEFAULT);
            break;
        case MqttState::Waiting:
            print(mqtt_state, "[!] getrennt, neuer Versuch");
            colors(mqtt_state, OTL_TUI_COLOR_BRIGHT_RED, OTL_TUI_COLOR_DEFAULT);
            break;
    }

    print(mqtt_network, "%s", net_if_is_up(net_if_get_default()) ? "verbunden" : "kein Link");
    if (status.last_error != 0) {
        print(mqtt_try, "%u, Fehler %d", status.tries, status.last_error);
    } else {
        print(mqtt_try, "%u", status.tries);
    }
    print(mqtt_rx, "%u", status.received);
    print(mqtt_tx, "%u", status.sent);
    print(mqtt_topic, "%s", status.received > 0 ? status.last_topic : "-");
    print(mqtt_payload, "%s", status.last_payload);
}

static void refresh_logs() {
    char copy[TUI_LOG_LINES][TUI_LOG_WIDTH + 1];
    static uint32_t shown;

    k_spinlock_key_t key = k_spin_lock(&log_lock);
    uint32_t count = log_count;
    memcpy(copy, log_lines, sizeof(copy));
    k_spin_unlock(&log_lock, key);

    if (count == shown) {
        return;
    }
    shown = count;

    uint32_t lines = MIN(count, TUI_LOG_LINES);
    for (uint32_t i = 0; i < lines; i++) {
        const char *text = copy[(count - lines + i) % TUI_LOG_LINES];
        print(logs[i], "%s", text);
        colors(logs[i], strstr(text, "<err>") ? OTL_TUI_COLOR_BRIGHT_RED :
                        strstr(text, "<wrn>") ? OTL_TUI_COLOR_BRIGHT_YELLOW :
                                                OTL_TUI_COLOR_BRIGHT_BLACK,
               OTL_TUI_COLOR_DEFAULT);
    }
}

static void refresh() {
    uint32_t s = k_uptime_get() / 1000;
    print(uptime, "%4u:%02u:%02u", s / 3600, s / 60 % 60, s % 60);
    refresh_outputs();
    refresh_mqtt();
    refresh_logs();
}

/* ---------------------------------------------------------------------------
 * Keys
 * ------------------------------------------------------------------------- */

static bool dimming() {
    return cfg.cross->state() == State::Selected;
}

static void clear_entry() {
    entry_len = 0;
    entry[0] = '\0';
}

static void on_up(OTL_TUI_HDL *hdl, void *args) {
    clear_entry();
    cfg.cross->press(dimming() ? CrossKey::Up : CrossKey::Left);
}

static void on_down(OTL_TUI_HDL *hdl, void *args) {
    clear_entry();
    cfg.cross->press(dimming() ? CrossKey::Down : CrossKey::Right);
}

static void on_enter(OTL_TUI_HDL *hdl, void *args) {
    if (entry_len > 0) {
        const Channel &channel = cfg.cross->channel(cfg.cross->position());
        channel.set(MIN(atoi(entry), channel.max));
        clear_entry();
    } else {
        cfg.cross->press(dimming() ? CrossKey::Leave : CrossKey::Enter);
    }
}

static void on_right(OTL_TUI_HDL *hdl, void *args) {
    cfg.cross->press(CrossKey::Enter);
}

static void on_back(OTL_TUI_HDL *hdl, void *args) {
    if (entry_len > 0) {
        clear_entry();
    } else {
        cfg.cross->press(CrossKey::Leave);
    }
}

static void on_backspace(OTL_TUI_HDL *hdl, void *args) {
    if (entry_len > 0) {
        entry[--entry_len] = '\0';
    }
}

static void on_digit(OTL_TUI_HDL *hdl, void *args) {
    cfg.cross->press(CrossKey::Enter);
    if (entry_len < 3) {
        entry[entry_len++] = (char)(intptr_t)args;
        entry[entry_len] = '\0';
    }
}

static void on_all_on(OTL_TUI_HDL *hdl, void *args) {
    clear_entry();
    cfg.all_on();
}

static void on_all_off(OTL_TUI_HDL *hdl, void *args) {
    clear_entry();
    cfg.all_off();
}

static void on_redraw(OTL_TUI_HDL *hdl, void *args) {
    hdl->options->redraw_all = true;
}

static void bind(char key, OTL_TUI_INPUT_CALLBACK callback, void *args = NULL) {
    if (otl_input_create(&tui, key, callback, args) == NULL) {
        out_of_memory = true;
    }
}

static void bind_keys() {
    bind(KEY_UP, on_up);
    bind(KEY_DOWN, on_down);
    bind(KEY_RIGHT, on_right);
    bind(KEY_LEFT, on_back);
    bind(KEY_ESC, on_back);
    bind(KEY_ENTER, on_enter);
    bind(KEY_BACKSPACE, on_backspace);
    for (char c = '0'; c <= '9'; c++) {
        bind(c, on_digit, (void *)(intptr_t)c);
    }
    bind('e', on_all_on);
    bind('a', on_all_off);
    bind('r', on_redraw);
}

/* ---------------------------------------------------------------------------
 * Thread
 * ------------------------------------------------------------------------- */

static void tui_run(void *p1, void *p2, void *p3) {
    int64_t last_key = 0;

    for (;;) {
        refresh();
        otl_update(&tui);

        while (read_key(&pending_key)) {
            // A terminal that was just opened has an empty screen
            if (k_uptime_get() - last_key > TUI_REDRAW_AFTER_IDLE_MS) {
                tui.options->redraw_all = true;
            }
            last_key = k_uptime_get();

            key_pending = true;
            otl_update(&tui);
        }

        k_sleep(K_MSEC(TUI_REFRESH_MS));
    }
}

int tui_start(const TuiConfig &config) {
    cfg = config;

    if (!device_is_ready(uart)) {
        return -1;
    }
    if (!otl_tui_create(&tui, malloc, free, otl_tx, otl_rx)) {
        return -1;
    }
    otl_update_rate(&tui, 0);

    build_screen();
    bind_keys();
    if (out_of_memory) {
        otl_tui_free(&tui);
        return -1;
    }

    if (uart_irq_callback_user_data_set(uart, uart_isr, NULL) != 0) {
        return -1;
    }
    uart_irq_rx_enable(uart);

    otl_tx("\x1b[?25l", 6);

    // Lower priority than everything that drives the outputs
    k_tid_t id = k_thread_create(&tui_thread, tui_stack, K_THREAD_STACK_SIZEOF(tui_stack),
                                 tui_run, NULL, NULL, NULL, 10, 0, K_NO_WAIT);
    k_thread_name_set(id, "TUI");
    return 0;
}
