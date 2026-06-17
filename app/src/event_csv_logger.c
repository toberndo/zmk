/*
 * Copyright (c) 2024 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * CSV event logger for hold-tap timing analysis.
 *
 * When CONFIG_ZMK_EVENT_CSV_LOG is enabled, every position_state_changed and
 * keycode_state_changed event is emitted as a single CSV line carrying the
 * event's real (k_uptime) timestamp -- the same value the hold-tap decision
 * logic compares against -- so a capture can be replayed offline to study
 * tap/hold timing and tune parameters like tapping-term-ms.
 *
 * Lines are emitted at info level on a dedicated "zmk_evlog" log module so they
 * are independent of CONFIG_ZMK_LOG_LEVEL; lower the global ZMK log level to cut
 * unrelated noise (and reduce the risk of CDC-ACM ring-buffer overflow drops)
 * while keeping these lines.
 *
 * Line formats (the leading "EVLOG," sentinel makes the lines easy to grep out
 * of the surrounding Zephyr log prefix `[time] <inf> zmk_evlog: `):
 *
 *   EVLOG,P,<timestamp_ms>,<position>,<state>,<source>
 *   EVLOG,K,<timestamp_ms>,<usage_page>,<keycode>,<state>,<implicit_mods>,<explicit_mods>
 *
 * Columns:
 *   P/K            event class: P = position, K = keycode
 *   timestamp_ms   int64 k_uptime milliseconds (event->timestamp)
 *   position       physical key position (P only)
 *   usage_page     HID usage page, decimal (K only)
 *   keycode        HID usage id, hex without 0x (K only)
 *   state          1 = pressed, 0 = released
 *   source         split source (0 = central/local for non-split builds)
 *   *_mods         implicit/explicit modifier bitfields, hex (K only)
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/keycode_state_changed.h>

LOG_MODULE_REGISTER(zmk_evlog, LOG_LEVEL_INF);

static int event_csv_logger_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *pos = as_zmk_position_state_changed(eh);
    if (pos != NULL) {
        LOG_INF("EVLOG,P,%lld,%u,%u,%u", pos->timestamp, pos->position, pos->state ? 1 : 0,
                pos->source);
        return ZMK_EV_EVENT_BUBBLE;
    }

    const struct zmk_keycode_state_changed *kc = as_zmk_keycode_state_changed(eh);
    if (kc != NULL) {
        LOG_INF("EVLOG,K,%lld,%u,%02X,%u,%02X,%02X", kc->timestamp, kc->usage_page, kc->keycode,
                kc->state ? 1 : 0, kc->implicit_modifiers, kc->explicit_modifiers);
        return ZMK_EV_EVENT_BUBBLE;
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(event_csv_logger, event_csv_logger_listener);
ZMK_SUBSCRIPTION(event_csv_logger, zmk_position_state_changed);
ZMK_SUBSCRIPTION(event_csv_logger, zmk_keycode_state_changed);
