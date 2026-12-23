/*
 * 맥 앱(InputSync) ↔ 키보드 통로. 왼쪽(central) 반쪽에만 들어간다.
 *
 * 서비스  3f9a0001-6b1d-4c57-9a52-390390390390
 * 쓰기    3f9a0002  [종류, 번호, 값]
 *           종류 0x01 = 한영, 값 0 = 영문, 1 = 한글 (토글이 아니라 절대값)
 *           모르는 종류는 무시한다 (0x02 = AI 작업 상태, 예약)
 * 읽기·알림 3f9a0003  [판 1, 마지막으로 처리한 번호, 한글 0/1, 이 연결이 입력 대상 0/1]
 *
 * 지금 글자를 받는 기기(블루투스 슬롯)의 요청만 따른다.
 * 앱을 쓰는 맥과 연결이 끊기면(맥 끄기·재시동·잠자기) 영문으로 돌린다: 다음에 칠 것이 로그인 암호다.
 * 앱이 없거나 끊기면 키보드는 예전처럼 혼자 전환한다.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>

#include <sebeol390.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define HL_UUID(n) BT_UUID_128_ENCODE(0x3f9a0000 + (n), 0x6b1d, 0x4c57, 0x9a52, 0x390390390390)

#define HL_VERSION 1
#define HL_TYPE_LANG 0x01

struct hl_msg {
    bt_addr_le_t from;
    uint8_t seq;
    uint8_t value;
};

K_MSGQ_DEFINE(hl_queue, sizeof(struct hl_msg), 8, 4);

static uint8_t last_seq;
static bt_addr_le_t app_addr; /* 앱이 도는 맥. 상태 칸을 읽거나 쓴 기기 */
static bool app_known;

static void remember_app(struct bt_conn *conn) {
    bt_addr_le_copy(&app_addr, bt_conn_get_dst(conn));
    app_known = true;
}

/* 이 상대가 지금 글자를 받는 기기인가 */
static bool is_target(const bt_addr_le_t *addr) {
    struct zmk_endpoint_instance ep = zmk_endpoints_selected();
    return ep.transport == ZMK_TRANSPORT_BLE &&
           zmk_ble_profile_index(addr) == ep.ble.profile_index;
}

static void fill_state(uint8_t out[4], const bt_addr_le_t *addr) {
    out[0] = HL_VERSION;
    out[1] = last_seq;
    out[2] = sebeol390_is_hangul() ? 1 : 0;
    out[3] = is_target(addr) ? 1 : 0;
}

static ssize_t read_state(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf,
                          uint16_t len, uint16_t offset) {
    uint8_t st[4];
    remember_app(conn);
    fill_state(st, bt_conn_get_dst(conn));
    return bt_gatt_attr_read(conn, attr, buf, len, offset, st, sizeof(st));
}

static void apply_work_cb(struct k_work *work);
static K_WORK_DEFINE(apply_work, apply_work_cb);

static ssize_t write_cmd(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf,
                         uint16_t len, uint16_t offset, uint8_t flags) {
    const uint8_t *d = buf;

    if (offset != 0) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_OFFSET);
    }
    if (len < 3) {
        return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    if (d[0] != HL_TYPE_LANG) {
        return len;
    }
    if (d[2] > 1) {
        return BT_GATT_ERR(BT_ATT_ERR_VALUE_NOT_ALLOWED);
    }

    remember_app(conn);
    struct hl_msg m = {.seq = d[1], .value = d[2]};
    bt_addr_le_copy(&m.from, bt_conn_get_dst(conn));
    if (k_msgq_put(&hl_queue, &m, K_NO_WAIT) != 0) {
        return BT_GATT_ERR(BT_ATT_ERR_INSUFFICIENT_RESOURCES);
    }
    k_work_submit(&apply_work);
    return len;
}

static void ccc_changed(const struct bt_gatt_attr *attr, uint16_t value) {}

BT_GATT_SERVICE_DEFINE(
    hostlink_svc, BT_GATT_PRIMARY_SERVICE(BT_UUID_DECLARE_128(HL_UUID(1))),
    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_128(HL_UUID(2)), BT_GATT_CHRC_WRITE,
                           BT_GATT_PERM_WRITE_ENCRYPT, NULL, write_cmd, NULL),
    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_128(HL_UUID(3)), BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                           BT_GATT_PERM_READ_ENCRYPT, read_state, NULL, NULL),
    BT_GATT_CCC(ccc_changed, BT_GATT_PERM_READ_ENCRYPT | BT_GATT_PERM_WRITE_ENCRYPT));

#define STATE_ATTR (&hostlink_svc.attrs[4])

static void notify_one(struct bt_conn *conn, void *data) {
    struct bt_conn_info info;
    uint8_t st[4];

    /* 오른쪽 반쪽과의 연결은 건너뛴다 */
    if (bt_conn_get_info(conn, &info) != 0 || info.state != BT_CONN_STATE_CONNECTED ||
        info.role != BT_CONN_ROLE_PERIPHERAL ||
        !bt_gatt_is_subscribed(conn, STATE_ATTR, BT_GATT_CCC_NOTIFY)) {
        return;
    }
    fill_state(st, bt_conn_get_dst(conn));
    int err = bt_gatt_notify(conn, STATE_ATTR, st, sizeof(st));
    if (err != 0) {
        LOG_DBG("hostlink notify failed (%d)", err);
    }
}

static int8_t told_lang = -1; /* 마지막으로 알린 한영 */
static atomic_t force_tell;   /* 같아도 알린다: 요청에 대한 답, 연결 대상 변경 */

static void notify_work_cb(struct k_work *work) {
    int8_t lang = sebeol390_is_hangul() ? 1 : 0;

    /* SpaceFn 처럼 한영과 상관없는 층 변화에는 전파를 쓰지 않는다 */
    if (!atomic_set(&force_tell, 0) && lang == told_lang) {
        return;
    }
    told_lang = lang;
    bt_conn_foreach(BT_CONN_TYPE_LE, notify_one, NULL);
}
static K_WORK_DELAYABLE_DEFINE(notify_work, notify_work_cb);

static void apply_work_cb(struct k_work *work) {
    struct hl_msg m;

    while (k_msgq_get(&hl_queue, &m, K_NO_WAIT) == 0) {
        if (is_target(&m.from)) {
            sebeol390_set_hangul(m.value == 1);
            last_seq = m.seq;
        }
    }
    atomic_set(&force_tell, 1);
    k_work_reschedule(&notify_work, K_NO_WAIT);
}

static void lost_work_cb(struct k_work *work) {
    if (app_known && zmk_ble_active_profile_index() == zmk_ble_profile_index(&app_addr) &&
        zmk_endpoints_selected().transport == ZMK_TRANSPORT_BLE) {
        sebeol390_set_hangul(false);
    }
}
static K_WORK_DEFINE(lost_work, lost_work_cb);

static void hl_disconnected(struct bt_conn *conn, uint8_t reason) {
    if (app_known && bt_addr_le_cmp(bt_conn_get_dst(conn), &app_addr) == 0) {
        k_work_submit(&lost_work);
    }
}

BT_CONN_CB_DEFINE(hostlink_conn_cb) = {.disconnected = hl_disconnected};

/* 층이나 연결 대상이 바뀌면 잠깐 모았다가 한 번만 알린다 */
static int hostlink_listener(const zmk_event_t *eh) {
    if (as_zmk_endpoint_changed(eh) != NULL) {
        atomic_set(&force_tell, 1);
    }
    k_work_schedule(&notify_work, K_MSEC(30));
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(hostlink, hostlink_listener);
ZMK_SUBSCRIPTION(hostlink, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(hostlink, zmk_endpoint_changed);
