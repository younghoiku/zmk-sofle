/*
 * 390M 모아치기 키 번호 (키맵과 엔진이 같이 쓴다)
 * 받침 0~10, 모음 11~27, 첫소리 28~41, Space 42
 * SPDX-License-Identifier: MIT
 */
#pragma once

/* 받침 (왼손 + 엄지 + 숫자줄) */
#define MOA_JS 0   /* Q  ㅅ */
#define MOA_JR 1   /* W  ㄹ */
#define MOA_JO 2   /* A  ㅇ */
#define MOA_JN 3   /* S  ㄴ */
#define MOA_JM 4   /* Z  ㅁ */
#define MOA_JG 5   /* X  ㄱ */
#define MOA_T1 6   /* 왼 엄지 Space 자리  ㅂ */
#define MOA_T2 7   /* 왼 엄지 Enter 자리  ㅎ */
#define MOA_N1 8   /* 1  ㅎ */
#define MOA_N2 9   /* 2  ㅆ */
#define MOA_N3 10  /* 3  ㅂ */

/* 모음 */
#define MOA_VYEO 11 /* E ㅕ */
#define MOA_VAE  12 /* R ㅐ */
#define MOA_VEO  13 /* T ㅓ */
#define MOA_VI   14 /* D ㅣ */
#define MOA_VA   15 /* F ㅏ */
#define MOA_VEU  16 /* G ㅡ */
#define MOA_VE   17 /* C ㅔ */
#define MOA_VO   18 /* V ㅗ */
#define MOA_VU   19 /* B ㅜ */
#define MOA_N4   20 /* 4 ㅛ */
#define MOA_N5   21 /* 5 ㅠ */
#define MOA_N6   22 /* 6 ㅑ */
#define MOA_N7   23 /* 7 ㅖ */
#define MOA_N8   24 /* 8 ㅢ */
#define MOA_N9   25 /* 9 ㅜ */
#define MOA_SL   26 /* /  오른ㅗ (겹모음 시프트) */
#define MOA_GY   27 /* 오른 엄지 Enter 자리: 혼자 = Enter, 같이 = 겹모음 시프트 */

/* 첫소리 (오른손) */
#define MOA_CR 28 /* Y ㄹ */
#define MOA_CD 29 /* U ㄷ */
#define MOA_CM 30 /* I ㅁ */
#define MOA_CC 31 /* O ㅊ */
#define MOA_CP 32 /* P ㅍ */
#define MOA_CN 33 /* H ㄴ */
#define MOA_CO 34 /* J ㅇ (생략 가능, 다른 첫소리와 = 된소리) */
#define MOA_CG 35 /* K ㄱ */
#define MOA_CJ 36 /* L ㅈ */
#define MOA_CB 37 /* ; ㅂ */
#define MOA_CT 38 /* ' ㅌ */
#define MOA_CS 39 /* N ㅅ */
#define MOA_CH 40 /* M ㅎ */
#define MOA_N0 41 /* 0 ㅋ */

#define MOA_SPACE 42 /* 오른 Space (톡) */
