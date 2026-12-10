/*
 * 390M 모아치기 — ZMK 연결부
 *
 * &moa ID     : 모아치기 키 (번호는 dt-bindings/moa390.h)
 * &moakp KEY  : 모아 둔 글자를 먼저 내보낸 뒤 KEY (Backspace, 쉼표, 수정키 등)
 * &moatm MS   : 묶음 타이머를 MS 밀리초로
 * 층이 바뀌면(Shift 숫자 패드, SpaceFn 등) 모아 둔 글자를 먼저 내보낸다.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>

#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>

#include "moa390_core.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static int64_t emit_ts;

static uint32_t char_to_code(char c) {
    if (c >= 'a' && c <= 'z') {
        return A + (c - 'a');
    }
    if (c >= 'A' && c <= 'Z') {
        return LS((A + (c - 'A')));
    }
    if (c == ' ') {
        return SPACE;
    }
    if (c == '\n') {
        return ENTER;
    }
    if (c == '\b') {
        return BACKSPACE;
    }
    return 0;
}

static void emit(const char *keys, void *ctx) {
    ARG_UNUSED(ctx);
    for (const char *p = keys; *p; p++) {
        uint32_t code = char_to_code(*p);
        if (code == 0) {
            continue;
        }
        raise_zmk_keycode_state_changed_from_encoded(code, true, emit_ts);
        raise_zmk_keycode_state_changed_from_encoded(code, false, emit_ts);
    }
}

static int moa390_init(void) {
    moa_init(emit, NULL);
    moa_set_timeout(CONFIG_ZMK_MOA390_TIMEOUT_MS);
    return 0;
}
SYS_INIT(moa390_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

/* 층이 바뀌면 먼저 내보낸다 */
static int moa_layer_listener(const zmk_event_t *eh) {
    const struct zmk_layer_state_changed *ev = as_zmk_layer_state_changed(eh);
    if (ev != NULL) {
        if (moa_busy()) {
            emit_ts = ev->timestamp;
            moa_flush_all();
        }
        moa_break();
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(moa390_layer, moa_layer_listener);
ZMK_SUBSCRIPTION(moa390_layer, zmk_layer_state_changed);

/* ---------- &moa ---------- */
#define DT_DRV_COMPAT zmk_behavior_moa390
#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int moa_pressed(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    emit_ts = event.timestamp;
    moa_press((uint8_t)binding->param1, event.timestamp);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int moa_released(struct zmk_behavior_binding *binding,
                        struct zmk_behavior_binding_event event) {
    emit_ts = event.timestamp;
    moa_release((uint8_t)binding->param1, event.timestamp);
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api moa_api = {
    .binding_pressed = moa_pressed,
    .binding_released = moa_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &moa_api);
#endif
#undef DT_DRV_COMPAT

/* ---------- &seq (이어치기층) ---------- */
#define DT_DRV_COMPAT zmk_behavior_moa390_seq
#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int seq_pressed(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    emit_ts = event.timestamp;
    seq_press((uint8_t)binding->param1, event.timestamp);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int seq_released(struct zmk_behavior_binding *binding,
                        struct zmk_behavior_binding_event event) {
    emit_ts = event.timestamp;
    seq_release((uint8_t)binding->param1, event.timestamp);
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api seq_api = {
    .binding_pressed = seq_pressed,
    .binding_released = seq_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &seq_api);
#endif
#undef DT_DRV_COMPAT

/* ---------- &moakp ---------- */
#define DT_DRV_COMPAT zmk_behavior_moa390_kp
#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int moakp_pressed(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
    emit_ts = event.timestamp;
    moa_flush_all();
    moa_break();
    return raise_zmk_keycode_state_changed_from_encoded(binding->param1, true, event.timestamp);
}

static int moakp_released(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    return raise_zmk_keycode_state_changed_from_encoded(binding->param1, false, event.timestamp);
}

static const struct behavior_driver_api moakp_api = {
    .binding_pressed = moakp_pressed,
    .binding_released = moakp_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &moakp_api);
#endif
#undef DT_DRV_COMPAT

/* ---------- &moatm ---------- */
#define DT_DRV_COMPAT zmk_behavior_moa390_timer
#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int moatm_pressed(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
    moa_set_timeout((int)binding->param1);
    LOG_INF("moa390 timer %d ms", (int)binding->param1);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int moatm_released(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api moatm_api = {
    .binding_pressed = moatm_pressed,
    .binding_released = moatm_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &moatm_api);
#endif
#undef DT_DRV_COMPAT
