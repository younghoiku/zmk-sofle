/*
 * 390M 모아치기 엔진
 *
 * 1) 키 묶음: 첫 키 뒤 타이머가 지난 다음 새 키가 오거나, 묶음의 키를 모두 떼면 끊는다.
 * 2) 묶음을 역할별(첫소리·모음·받침)로 나눠 낱자로 바꾼다 (390 단일 키 또는 같이 누르기 표).
 * 3) 첫소리가 없으면 ㅇ. 첫소리만 있는 묶음은 다음 모음 묶음에 붙이고,
 *    받침만 있는 묶음은 앞 글자에 붙인다 (두벌식 입력기가 받침으로 조합).
 * 4) Space가 묶음 중에 눌리면 글자 뒤에 띄운다. 겹모음 엄지만 혼자 누르면 Enter.
 *
 * SPDX-License-Identifier: MIT
 */
#include "moa390_core.h"
#include <string.h>
#include "../include/dt-bindings/moa390.h"

/* ---------- 낱자 → 두벌식 키 ---------- */
enum { CHO_N = 19, JUNG_N = 21, JONG_N = 28 };
/* 첫소리 순서: ㄱㄲㄴㄷㄸㄹㅁㅂㅃㅅㅆㅇㅈㅉㅊㅋㅌㅍㅎ */
static const char *const CHO_K[CHO_N] = {"r", "R", "s", "e", "E", "f", "a", "q", "Q", "t",
                                         "T", "d", "w", "W", "c", "z", "x", "v", "g"};
/* 모음 순서: ㅏㅐㅑㅒㅓㅔㅕㅖㅗㅘㅙㅚㅛㅜㅝㅞㅟㅠㅡㅢㅣ */
static const char *const JUNG_K[JUNG_N] = {"k",  "o",  "i",  "O",  "j", "p",  "u",
                                           "P",  "h",  "hk", "ho", "hl", "y", "n",
                                           "nj", "np", "nl", "b",  "m", "ml", "l"};
/* 받침 순서: (없음)ㄱㄲㄳㄴㄵㄶㄷㄹㄺㄻㄼㄽㄾㄿㅀㅁㅂㅄㅅㅆㅇㅈㅊㅋㅌㅍㅎ */
static const char *const JONG_K[JONG_N] = {"",   "r",  "R",  "rt", "s",  "sw", "sg",
                                           "e",  "f",  "fr", "fa", "fq", "ft", "fx",
                                           "fv", "fg", "a",  "q",  "qt", "t",  "T",
                                           "d",  "w",  "c",  "z",  "x",  "v",  "g"};

enum { C_G, C_GG, C_N, C_D, C_DD, C_R, C_M, C_B, C_BB, C_S, C_SS, C_O, C_J, C_JJ, C_CH, C_K, C_T, C_P, C_H };
enum { V_A, V_AE, V_YA, V_YAE, V_EO, V_E, V_YEO, V_YE, V_O, V_WA, V_WAE, V_OE, V_YO, V_U, V_WO, V_WE, V_WI, V_YU, V_EU, V_UI, V_I };
enum { J_NONE, J_G, J_GG, J_GS, J_N, J_NJ, J_NH, J_D, J_R, J_RG, J_RM, J_RB, J_RS, J_RT, J_RP, J_RH, J_M, J_B, J_BS, J_S, J_SS, J_O, J_J, J_CH, J_K, J_T, J_P, J_H };

#define B(x) (1ULL << (x))

struct pat { uint64_t keys; int8_t out; };

static const struct pat CHO_T[] = {
    {B(MOA_CR), C_R}, {B(MOA_CD), C_D}, {B(MOA_CM), C_M}, {B(MOA_CC), C_CH}, {B(MOA_CP), C_P},
    {B(MOA_CN), C_N}, {B(MOA_CO), C_O}, {B(MOA_CG), C_G}, {B(MOA_CJ), C_J},  {B(MOA_CB), C_B},
    {B(MOA_CT), C_T}, {B(MOA_CS), C_S}, {B(MOA_CH), C_H}, {B(MOA_N0), C_K},
    /* +ㅇ = 된소리, +ㅎ = 거센소리 */
    {B(MOA_CO) | B(MOA_CG), C_GG}, {B(MOA_CO) | B(MOA_CD), C_DD}, {B(MOA_CO) | B(MOA_CB), C_BB},
    {B(MOA_CO) | B(MOA_CS), C_SS}, {B(MOA_CO) | B(MOA_CJ), C_JJ}, {B(MOA_CG) | B(MOA_CH), C_K},
};

/* 모음: 9(ㅜ)는 B로, 겹모음 엄지는 /로 바꾼 뒤 찾는다 */
static const struct pat JUNG_T[] = {
    {B(MOA_VYEO), V_YEO}, {B(MOA_VAE), V_AE}, {B(MOA_VEO), V_EO}, {B(MOA_VI), V_I},
    {B(MOA_VA), V_A},     {B(MOA_VEU), V_EU}, {B(MOA_VE), V_E},   {B(MOA_VO), V_O},
    {B(MOA_VU), V_U},     {B(MOA_N4), V_YO},  {B(MOA_N5), V_YU},  {B(MOA_N6), V_YA},
    {B(MOA_N7), V_YE},    {B(MOA_N8), V_UI},  {B(MOA_SL), V_O},
    /* 겹모음 시프트 */
    {B(MOA_VEU) | B(MOA_SL), V_YA}, {B(MOA_VYEO) | B(MOA_SL), V_YAE}, {B(MOA_VE) | B(MOA_SL), V_YE},
    {B(MOA_VO) | B(MOA_SL), V_YO},  {B(MOA_VU) | B(MOA_SL), V_YU},    {B(MOA_VA) | B(MOA_SL), V_WA},
    {B(MOA_VAE) | B(MOA_SL), V_WAE}, {B(MOA_VI) | B(MOA_SL), V_OE},   {B(MOA_VEO) | B(MOA_SL), V_WO},
    /* 나머지 셋 */
    {B(MOA_VE) | B(MOA_VU), V_WE}, {B(MOA_VI) | B(MOA_VU), V_WI}, {B(MOA_VI) | B(MOA_VEU), V_UI},
    /* 390식 왼ㅗ·ㅜ 조합 */
    {B(MOA_VO) | B(MOA_VA), V_WA}, {B(MOA_VO) | B(MOA_VAE), V_WAE}, {B(MOA_VO) | B(MOA_VI), V_OE},
    {B(MOA_VU) | B(MOA_VEO), V_WO},
};

/* 받침: 1(ㅎ)은 엄지2로, 3(ㅂ)은 엄지1로 바꾼 뒤 찾는다 */
static const struct pat JONG_T[] = {
    {B(MOA_JS), J_S}, {B(MOA_JR), J_R}, {B(MOA_JO), J_O}, {B(MOA_JN), J_N}, {B(MOA_JM), J_M},
    {B(MOA_JG), J_G}, {B(MOA_T1), J_B}, {B(MOA_T2), J_H}, {B(MOA_N2), J_SS},
    /* 원리대로 */
    {B(MOA_JG) | B(MOA_JO), J_GG}, {B(MOA_JG) | B(MOA_T2), J_K}, {B(MOA_JS) | B(MOA_T2), J_CH},
    {B(MOA_T1) | B(MOA_T2), J_P},  {B(MOA_JS) | B(MOA_JG), J_GS}, {B(MOA_JN) | B(MOA_T2), J_NH},
    {B(MOA_JR) | B(MOA_JM), J_RM}, {B(MOA_JR) | B(MOA_T1), J_RB}, {B(MOA_JS) | B(MOA_JR), J_RS},
    {B(MOA_JR) | B(MOA_T2), J_RH}, {B(MOA_JS) | B(MOA_T1), J_BS},
    /* 따로 외울 8개 */
    {B(MOA_JO) | B(MOA_JN), J_SS}, {B(MOA_JS) | B(MOA_JN), J_D},  {B(MOA_JN) | B(MOA_JM), J_J},
    {B(MOA_JM) | B(MOA_JG), J_T},  {B(MOA_JR) | B(MOA_JO), J_RG}, {B(MOA_JN) | B(MOA_T1), J_NJ},
    {B(MOA_JO) | B(MOA_T1), J_RP}, {B(MOA_JO) | B(MOA_T2), J_RT},
};

#define NPAT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define ROLE_JONG (B(11) - 1)                       /* 0~10 */
#define ROLE_JUNG (((B(28) - 1)) & ~ROLE_JONG)      /* 11~27 */
#define ROLE_CHO (((B(42) - 1)) & ~(B(28) - 1))     /* 28~41 */

static int lookup(const struct pat *t, int n, uint64_t keys) {
    for (int i = 0; i < n; i++) {
        if (t[i].keys == keys) {
            return t[i].out;
        }
    }
    return -1;
}

/* ---------- 상태 ---------- */
static moa_emit_fn emit_fn;
static void *emit_ctx;
static int timeout_ms = 40;
static uint64_t buf, held;
static int64_t t0;
static bool space_after;
static int pend_cho = -1, pend_jong = J_NONE; /* 첫소리만 먼저 온 묶음 */
static bool open_syl;                          /* 방금 낸 글자에 받침을 붙일 수 있다 */

static void out(const char *s) {
    if (s[0] != '\0' && emit_fn) {
        emit_fn(s, emit_ctx);
    }
}

void moa_init(moa_emit_fn emit, void *ctx) {
    emit_fn = emit;
    emit_ctx = ctx;
    buf = held = 0;
    space_after = false;
    pend_cho = -1;
    pend_jong = J_NONE;
    open_syl = false;
}

void moa_set_timeout(int ms) { timeout_ms = ms; }
int moa_get_timeout(void) { return timeout_ms; }
bool moa_busy(void) { return buf != 0 || pend_cho >= 0; }

static void flush_pending(void) {
    if (pend_cho >= 0) {
        out(CHO_K[pend_cho]);
        out(JONG_K[pend_jong]);
        pend_cho = -1;
        pend_jong = J_NONE;
        open_syl = false;
    }
}

static void decode(uint64_t keys) {
    /* 겹모음 엄지만 혼자 = Enter */
    if (keys == B(MOA_GY)) {
        flush_pending();
        out("\n");
        open_syl = false;
        return;
    }
    uint64_t kc = keys & ROLE_CHO, kv = keys & ROLE_JUNG, kj = keys & ROLE_JONG;
    if (kv & B(MOA_GY)) { kv = (kv & ~B(MOA_GY)) | B(MOA_SL); }
    if (kv & B(MOA_N9)) { kv = (kv & ~B(MOA_N9)) | B(MOA_VU); }
    if (kj & B(MOA_N1)) { kj = (kj & ~B(MOA_N1)) | B(MOA_T2); }
    if (kj & B(MOA_N3)) { kj = (kj & ~B(MOA_N3)) | B(MOA_T1); }

    int c = kc ? lookup(CHO_T, NPAT(CHO_T), kc) : -2;
    int v = kv ? lookup(JUNG_T, NPAT(JUNG_T), kv) : -2;
    int j = kj ? lookup(JONG_T, NPAT(JONG_T), kj) : J_NONE;
    if (c == -1 || v == -1 || j == -1) {
        return; /* 표에 없는 묶음은 버린다 */
    }

    if (v >= 0) {
        if (c < 0) {
            if (pend_cho >= 0) {
                c = pend_cho;
                if (j == J_NONE) {
                    j = pend_jong;
                }
                pend_cho = -1;
                pend_jong = J_NONE;
            } else {
                c = C_O; /* 첫소리 ㅇ 생략 */
            }
        } else {
            flush_pending();
        }
        out(CHO_K[c]);
        out(JUNG_K[v]);
        out(JONG_K[j]);
        open_syl = true; /* 받침이 있어도 입력기가 겹받침으로 합칠 수 있다 */
        return;
    }
    if (c >= 0) { /* 첫소리(+받침)만: 다음 모음을 기다린다 */
        flush_pending();
        pend_cho = c;
        pend_jong = j;
        return;
    }
    /* 받침만 */
    if (pend_cho >= 0 && pend_jong == J_NONE) {
        pend_jong = j;
        return;
    }
    flush_pending();
    out(JONG_K[j]); /* 앞 글자가 열려 있으면 입력기가 받침으로 붙인다 */
}

static void flush_chord(void) {
    uint64_t k = buf;
    buf = 0;
    if (k) {
        decode(k);
    }
    if (space_after) {
        space_after = false;
        flush_pending();
        out(" ");
        open_syl = false;
    }
}

void moa_flush_all(void) {
    flush_chord();
    flush_pending();
}

void moa_break(void) { open_syl = false; }

void moa_press(uint8_t id, int64_t t) {
    if (id == MOA_SPACE) {
        if (buf) {
            space_after = true; /* 글자 묶음과 같이: 글자 뒤에 띄운다 */
        } else {
            flush_pending();
            out(" ");
            open_syl = false;
        }
        return;
    }
    if (id > 41) {
        return;
    }
    if (buf && t - t0 > timeout_ms) {
        flush_chord(); /* 타이머가 지난 뒤 온 키는 새 묶음 */
    }
    if (!buf) {
        t0 = t;
    }
    buf |= B(id);
    held |= B(id);
}

void moa_release(uint8_t id, int64_t t) {
    (void)t;
    if (id > 41) {
        return;
    }
    held &= ~B(id);
    if (buf && !(held & buf)) {
        flush_chord();
    }
}
