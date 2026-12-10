/*
 * 390M 모아치기 엔진 (ZMK에 기대지 않는 부분 — 컴퓨터에서도 시험한다)
 * 출력은 두벌식 키 문자열: 소문자 = 그 키, 대문자 = Shift+키, ' ' = Space, '\n' = Enter, '\b' = Backspace
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef void (*moa_emit_fn)(const char *keys, void *ctx);

void moa_init(moa_emit_fn emit, void *ctx);
void moa_set_timeout(int ms);
int moa_get_timeout(void);
void moa_press(uint8_t id, int64_t t_ms);
void moa_release(uint8_t id, int64_t t_ms);
/* 다른 키가 나가기 전, 층이 바뀔 때: 모아 둔 것을 모두 내보낸다 */
void moa_flush_all(void);
/* 다른 키가 나갔다: 앞 글자에 받침을 붙이지 않는다 */
void moa_break(void);
bool moa_busy(void);

/* 이어치기층: 같은 역할 키가 사이에 다른 키 없이 연달아 눌려 겹치면 같이 누르기 표대로 합친다 */
void seq_press(uint8_t id, int64_t t_ms);
void seq_release(uint8_t id, int64_t t_ms);
