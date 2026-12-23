/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>

/* 지금 한글인가. Cmd·Ctrl·Alt 때문에 잠시 꺼 둔 동안도 한글로 친다. */
bool sebeol390_is_hangul(void);
/* 한글/영문을 절대값으로 맞춘다 (토글 아님, Caps Lock 도 보내지 않음).
 * 이미 같은 상태면 아무것도 안 한다. 이어치기/모아치기 선택은 그대로 둔다.
 * 시스템 작업 큐에서만 부른다. */
void sebeol390_set_hangul(bool on);
