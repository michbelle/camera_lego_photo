/**
 * @file button.c
 * @brief Debounced push button implementation.
 *
 * Strategy: the GPIO ISR only *arms* a one-shot software timer. When the
 * timer fires the pin is sampled again; a callback is emitted only if the
 * pin is still in the pressed state. This filters out contact bounce
 * without busy waiting.
 */
#include "button/button.h"

#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "button";

/** @brief Runtime state of the button module. */
static struct {
    gpio_num_t gpio;
    int active_level;
    int debounce_ms;
    button_cb_fn *cb;
    void *arg;
    esp_timer_handle_t timer;
} s_btn = {0};

/**
 * @brief Debounce timer callback: confirm the press and notify the app.
 * @param arg Unused.
 */
static void button_timer_cb(void *arg)
{
    (void)arg;
    int level = gpio_get_level(s_btn.gpio);
    if (level == s_btn.active_level) {
        ESP_LOGI(TAG, "press on GPIO%d", s_btn.gpio);
        if (s_btn.cb) {
            s_btn.cb(s_btn.arg);
        }
    }
}

/**
 * @brief GPIO ISR: any edge matching the press starts the debounce timer.
 * @param arg Unused.
 */
static void IRAM_ATTR button_isr_cb(void *arg)
{
    (void)arg;
    /* A running timer means the press is already being debounced. */
    if (s_btn.timer && !esp_timer_is_active(s_btn.timer)) {
        esp_timer_start_once(s_btn.timer, (uint64_t)s_btn.debounce_ms * 1000);
    }
}

esp_err_t button_init(gpio_num_t gpio, int active_level, int use_internal_pull,
                      int debounce_ms, button_cb_fn *cb, void *arg)
{
    s_btn.gpio = gpio;
    s_btn.active_level = active_level ? 1 : 0;
    s_btn.debounce_ms = debounce_ms > 0 ? debounce_ms : 40;
    s_btn.cb = cb;
    s_btn.arg = arg;

    gpio_config_t io = {
        .pin_bit_mask = 1ULL << gpio,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = (use_internal_pull && !active_level) ? GPIO_PULLUP_ENABLE
                                                           : GPIO_PULLUP_DISABLE,
        .pull_down_en = (use_internal_pull && active_level) ? GPIO_PULLDOWN_ENABLE
                                                            : GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    esp_err_t err = gpio_config(&io);
    if (err != ESP_OK) {
        return err;
    }

    /* The ISR service may already be installed by another module. */
    err = gpio_install_isr_service(0);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }
    err = gpio_isr_handler_add(gpio, button_isr_cb, NULL);
    if (err != ESP_OK) {
        return err;
    }

    const esp_timer_create_args_t timer_args = {
        .callback = button_timer_cb,
        .name = "btn_debounce",
    };
    err = esp_timer_create(&timer_args, &s_btn.timer);
    if (err != ESP_OK) {
        return err;
    }

    ESP_LOGI(TAG, "button on GPIO%d (active %s, debounce %d ms)",
             gpio, active_level ? "HIGH" : "LOW", s_btn.debounce_ms);
    return ESP_OK;
}

void button_deinit(void)
{
    if (s_btn.timer) {
        esp_timer_stop(s_btn.timer);
        esp_timer_delete(s_btn.timer);
        s_btn.timer = NULL;
    }
    if (s_btn.gpio) {
        gpio_isr_handler_remove(s_btn.gpio);
    }
    s_btn.cb = NULL;
}