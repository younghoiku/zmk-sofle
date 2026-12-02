/*
 * 세벌식 390 지원 (누피 sebeol390 펌웨어를 ZMK로 옮긴 것)
 *
 * 1) &dbl 동작: 같은 초성 키를 연달아 두 번 누르면
 *    Backspace 로 방금 들어간 자모를 지우고 쌍자음(두 번째 인자)을 보낸다.
 *    두벌식에서는 초성 ㄱ과 받침 ㄱ이 같은 키라서, 키코드가 아니라
 *    "어느 자리를 눌렀는가"로 판단한다.
 * 2) &hy 동작: 한영 키. Caps Lock 을 보내고, 아이패드 슬롯이면 한글층도 같이 켜고 끈다.
 * 3) 아이패드 슬롯을 떠나면(다른 블루투스 슬롯·유선) 한글층을 자동으로 끈다.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>

#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/hid.h>
#include <zmk/keymap.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define HANGUL_LAYER CONFIG_ZMK_SEBEOL390_HANGUL_LAYER
#define HSHIFT_LAYER CONFIG_ZMK_SEBEOL390_HSHIFT_LAYER
#define IPAD_PROFILE CONFIG_ZMK_SEBEOL390_IPAD_PROFILE
#define MAX_POS 128

/* ---------- 공통: 키를 누를 때마다 세는 계수기 ---------- */

static uint32_t press_count;
static int32_t dbl_last_pos = -1;

static int sebeol_position_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev != NULL && ev->state) {
        press_count++;
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sebeol390_pos, sebeol_position_listener);
ZMK_SUBSCRIPTION(sebeol390_pos, zmk_position_state_changed);

static bool on_ipad(void) {
    struct zmk_endpoint_instance ep = zmk_endpoints_selected();
    return ep.transport == ZMK_TRANSPORT_BLE && ep.ble.profile_index == IPAD_PROFILE;
}

static void hangul_off(void) {
    zmk_keymap_layer_deactivate(HSHIFT_LAYER);
    zmk_keymap_layer_deactivate(HANGUL_LAYER);
}

/* ---------- 3) 슬롯이 바뀌면 한글층 끄기 ---------- */

static int sebeol_endpoint_listener(const zmk_event_t *eh) {
    const struct zmk_endpoint_changed *ev = as_zmk_endpoint_changed(eh);
    if (ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    if (!(ev->endpoint.transport == ZMK_TRANSPORT_BLE &&
          ev->endpoint.ble.profile_index == IPAD_PROFILE)) {
        hangul_off();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sebeol390_ep, sebeol_endpoint_listener);
ZMK_SUBSCRIPTION(sebeol390_ep, zmk_endpoint_changed);

/* ---------- 1) &dbl : 연타 쌍자음 ---------- */

#define DT_DRV_COMPAT zmk_behavior_sebeol_double
#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static uint32_t dbl_last_count;
static uint32_t dbl_held[MAX_POS];

static int dbl_pressed(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    uint32_t out = binding->param1;

    bool doubled = (int32_t)event.position == dbl_last_pos &&
                   press_count == dbl_last_count + 1 && zmk_hid_get_explicit_mods() == 0;

    if (doubled) {
        /* 방금 들어간 홑자음을 지우고 쌍자음으로 바꾼다. 세 번째 누름은 다시 홑자음부터. */
        raise_zmk_keycode_state_changed_from_encoded(BACKSPACE, true, event.timestamp);
        raise_zmk_keycode_state_changed_from_encoded(BACKSPACE, false, event.timestamp);
        out = binding->param2;
        dbl_last_pos = -1;
    } else {
        dbl_last_pos = event.position;
        dbl_last_count = press_count;
    }

    if (event.position < MAX_POS) {
        dbl_held[event.position] = out;
    }
    return raise_zmk_keycode_state_changed_from_encoded(out, true, event.timestamp);
}

static int dbl_released(struct zmk_behavior_binding *binding,
                        struct zmk_behavior_binding_event event) {
    uint32_t out = binding->param1;
    if (event.position < MAX_POS && dbl_held[event.position] != 0) {
        out = dbl_held[event.position];
        dbl_held[event.position] = 0;
    }
    return raise_zmk_keycode_state_changed_from_encoded(out, false, event.timestamp);
}

static const struct behavior_driver_api dbl_api = {
    .binding_pressed = dbl_pressed,
    .binding_released = dbl_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &dbl_api);

#endif
#undef DT_DRV_COMPAT

/* ---------- 2) &hy : 한영 ---------- */

#define DT_DRV_COMPAT zmk_behavior_sebeol_hanyeong
#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int hy_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    if (on_ipad()) {
        if (zmk_keymap_layer_active(HANGUL_LAYER)) {
            hangul_off();
        } else {
            zmk_keymap_layer_activate(HANGUL_LAYER);
        }
    }
    dbl_last_pos = -1;
    return raise_zmk_keycode_state_changed_from_encoded(CAPSLOCK, true, event.timestamp);
}

static int hy_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    return raise_zmk_keycode_state_changed_from_encoded(CAPSLOCK, false, event.timestamp);
}

static const struct behavior_driver_api hy_api = {
    .binding_pressed = hy_pressed,
    .binding_released = hy_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &hy_api);

#endif
#undef DT_DRV_COMPAT
