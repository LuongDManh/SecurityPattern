#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "pattern_logic.h"
#include "pattern_fsm.h"
#include "button_handler.h"
#include "pattern_storage.h"
#include "led_status.h"

/* Mock storage for FSM tests */
static bool      g_mock_has_data = false;
static Pattern_t g_mock_pattern;
static int       g_mock_save_count = 0;

static bool mock_load(Pattern_t *out)
{
    if (!g_mock_has_data) {
        return false;
    }
    *out = g_mock_pattern;
    return true;
}

static bool mock_save(const Pattern_t *in)
{
    g_mock_pattern = *in;
    g_mock_has_data = true;
    g_mock_save_count++;
    return true;
}

static Pattern_t make_pattern(const uint8_t *dots, uint8_t len)
{
    Pattern_t p;
    Pattern_Reset(&p);
    for (uint8_t i = 0; i < len; i++) {
        Pattern_AddDot(&p, dots[i]);
    }
    return p;
}

static void test_pattern_logic(void)
{
    /* Length validation */
    const uint8_t short3[] = {0, 1, 2};
    Pattern_t p3 = make_pattern(short3, 3);
    assert(p3.length == 3);
    assert(!Pattern_IsValid(&p3));

    const uint8_t valid4[] = {0, 1, 2, 5};
    Pattern_t p4 = make_pattern(valid4, 4);
    assert(p4.length == 4);
    assert(Pattern_IsValid(&p4));

    /* Duplicate dot rejected */
    assert(!Pattern_AddDot(&p4, 1));
    assert(p4.length == 4);

    /* All 8 midpoint pairs in both directions */
    const uint8_t pairs[8][3] = {
        {0, 2, 1}, {3, 5, 4}, {6, 8, 7},
        {0, 6, 3}, {1, 7, 4}, {2, 8, 5},
        {0, 8, 4}, {2, 6, 4}
    };
    for (int i = 0; i < 8; i++) {
        assert(Pattern_GetMidpoint(pairs[i][0], pairs[i][1]) == pairs[i][2]);
        assert(Pattern_GetMidpoint(pairs[i][1], pairs[i][0]) == pairs[i][2]);

        Pattern_t p;
        Pattern_Reset(&p);
        assert(Pattern_AddDot(&p, pairs[i][0]));
        assert(Pattern_AddDot(&p, pairs[i][1]));
        assert(p.length == 3);
        assert(p.dots[0] == pairs[i][0]);
        assert(p.dots[1] == pairs[i][2]);
        assert(p.dots[2] == pairs[i][1]);
    }

    /* Knight/L-shaped moves must NOT insert a midpoint */
    const uint8_t knights[][2] = {
        {0, 5}, {0, 7}, {2, 3}, {2, 7}, {1, 6}, {1, 8}, {3, 2}, {3, 8}
    };
    for (size_t i = 0; i < sizeof(knights) / sizeof(knights[0]); i++) {
        assert(Pattern_GetMidpoint(knights[i][0], knights[i][1]) == -1);
        assert(Pattern_GetMidpoint(knights[i][1], knights[i][0]) == -1);
    }

    printf("[PASS] test_pattern_logic\n");
}

static void test_pattern_fsm(void)
{
    g_mock_has_data = false;
    g_mock_save_count = 0;

    PatternFSM_t fsm;
    PatternFSM_Init(&fsm, mock_load, mock_save, 100);
    /* First boot with empty flash enters REGISTER_DRAW and cannot cancel */
    assert(fsm.state == PATTERN_STATE_REGISTER_DRAW);
    assert(!PatternFSM_CanCancel(&fsm));

    /* Too short pattern rejected */
    const uint8_t d_short[] = {0, 1, 2};
    Pattern_t p_short = make_pattern(d_short, 3);
    PatternFSM_OnPatternSubmitted(&fsm, &p_short, 200);
    assert(fsm.state == PATTERN_STATE_REGISTER_DRAW);
    assert(fsm.feedback == PATTERN_FB_TOO_SHORT);

    /* Register draw -> confirm -> mismatch -> back to draw */
    const uint8_t d_z[] = {0, 1, 2, 4, 6, 7, 8};
    const uint8_t d_other[] = {0, 3, 6, 7};
    Pattern_t p_z = make_pattern(d_z, 7);
    Pattern_t p_other = make_pattern(d_other, 4);

    PatternFSM_OnPatternSubmitted(&fsm, &p_z, 500);
    assert(fsm.state == PATTERN_STATE_REGISTER_CONFIRM);
    PatternFSM_OnPatternSubmitted(&fsm, &p_other, 1000);
    assert(fsm.state == PATTERN_STATE_REGISTER_DRAW);
    assert(fsm.feedback == PATTERN_FB_MISMATCH);
    assert(g_mock_save_count == 0);

    /* Register draw -> confirm -> match -> SAVED -> LOCKED after 2s */
    PatternFSM_OnPatternSubmitted(&fsm, &p_z, 2000);
    assert(fsm.state == PATTERN_STATE_REGISTER_CONFIRM);
    PatternFSM_OnPatternSubmitted(&fsm, &p_z, 2500);
    assert(fsm.state == PATTERN_STATE_REGISTER_SAVED);
    assert(g_mock_save_count == 1);
    PatternFSM_Tick(&fsm, 4499);
    assert(fsm.state == PATTERN_STATE_REGISTER_SAVED);
    PatternFSM_Tick(&fsm, 4500);
    assert(fsm.state == PATTERN_STATE_LOCKED);

    /* Unlock correct -> UNLOCKED -> LOCKED after 5s */
    PatternFSM_OnPatternSubmitted(&fsm, &p_z, 5000);
    assert(fsm.state == PATTERN_STATE_UNLOCKED);
    PatternFSM_Tick(&fsm, 9999);
    assert(fsm.state == PATTERN_STATE_UNLOCKED);
    PatternFSM_Tick(&fsm, 10000);
    assert(fsm.state == PATTERN_STATE_LOCKED);

    /* 5 consecutive wrong attempts -> LOCKOUT 15s */
    for (int i = 0; i < 4; i++) {
        PatternFSM_OnPatternSubmitted(&fsm, &p_other, 11000 + (uint32_t)i * 100);
        assert(fsm.state == PATTERN_STATE_LOCKED);
        assert(fsm.wrong_attempts == (uint8_t)(i + 1));
    }
    PatternFSM_OnPatternSubmitted(&fsm, &p_other, 12000);
    assert(fsm.state == PATTERN_STATE_LOCKOUT);
    assert(!PatternFSM_IsInputEnabled(&fsm));

    /* Input ignored during lockout */
    PatternFSM_OnPatternSubmitted(&fsm, &p_z, 15000);
    assert(fsm.state == PATTERN_STATE_LOCKOUT);

    /* Hardware override: 3s long press during LOCKOUT enters REGISTER_DRAW */
    PatternFSM_OnLongPress3s(&fsm, 16000);
    assert(fsm.state == PATTERN_STATE_REGISTER_DRAW);
    assert(PatternFSM_CanCancel(&fsm));

    /* 3s long press ignored while already in REGISTER_DRAW */
    PatternFSM_OnLongPress3s(&fsm, 17000);
    assert(fsm.state == PATTERN_STATE_REGISTER_DRAW);

    /* 3s long press in REGISTER_CONFIRM resets back to REGISTER_DRAW */
    PatternFSM_OnPatternSubmitted(&fsm, &p_other, 18000);
    assert(fsm.state == PATTERN_STATE_REGISTER_CONFIRM);
    PatternFSM_OnLongPress3s(&fsm, 19000);
    assert(fsm.state == PATTERN_STATE_REGISTER_DRAW);

    /* Cancel returns to LOCKED when stored pattern exists */
    PatternFSM_OnCancel(&fsm, 20000);
    assert(fsm.state == PATTERN_STATE_LOCKED);

    /* Lockout expiration after 15s */
    for (int i = 0; i < 5; i++) {
        PatternFSM_OnPatternSubmitted(&fsm, &p_other, 21000 + (uint32_t)i * 100);
    }
    assert(fsm.state == PATTERN_STATE_LOCKOUT);
    PatternFSM_Tick(&fsm, 21400 + 14999);
    assert(fsm.state == PATTERN_STATE_LOCKOUT);
    PatternFSM_Tick(&fsm, 21400 + 15000);
    assert(fsm.state == PATTERN_STATE_LOCKED);
    assert(fsm.wrong_attempts == 0);

    printf("[PASS] test_pattern_fsm\n");
}

static void test_button_handler(void)
{
    ButtonHandler_t btn;
    ButtonHandler_Init(&btn, 0);

    /* 20ms glitch ignored */
    assert(!ButtonHandler_Update(&btn, true, 10));
    assert(!ButtonHandler_Update(&btn, true, 25));
    assert(!ButtonHandler_Update(&btn, false, 30));
    assert(!ButtonHandler_IsHolding(&btn));

    /* Press and hold 1500ms -> release before 3s */
    assert(!ButtonHandler_Update(&btn, true, 100));
    assert(!ButtonHandler_Update(&btn, true, 130)); /* debounced press starts at 130 */
    assert(ButtonHandler_IsHolding(&btn));
    assert(!ButtonHandler_Update(&btn, true, 1630)); /* 1500ms held -> 50% */
    assert(ButtonHandler_GetProgressPct(&btn) == 50);
    assert(!ButtonHandler_Update(&btn, false, 1650));
    assert(!ButtonHandler_Update(&btn, false, 1680));
    assert(ButtonHandler_GetProgressPct(&btn) == 0);

    /* Hold >= 3000ms -> one-shot fires once */
    assert(!ButtonHandler_Update(&btn, true, 2000));
    assert(!ButtonHandler_Update(&btn, true, 2030)); /* press starts at 2030 */
    assert(!ButtonHandler_Update(&btn, true, 5029));
    assert(ButtonHandler_Update(&btn, true, 5030));  /* fires! */
    assert(!ButtonHandler_Update(&btn, true, 6000)); /* must NOT fire again while held */

    printf("[PASS] test_button_handler\n");
}

static void test_storage_and_torn_write(void)
{
    assert(sizeof(PatternFlashRecord_t) == 32U);

    PatternFlashRecord_t sector[8];
    memset(sector, 0xFF, sizeof(sector));

    Pattern_t loaded;
    uint32_t seq = 0;
    assert(!PatternStorage_LoadFromBuffer(sector, 8, &loaded, &seq));
    assert(PatternStorage_FindNextSlot(sector, 8) == 0U);

    /* Write slot 0 */
    const uint8_t d1[] = {0, 1, 2, 5};
    Pattern_t p1 = make_pattern(d1, 4);
    PatternStorage_PackRecord(&sector[0], &p1, 1);
    assert(PatternStorage_ValidateRecord(&sector[0]));
    assert(PatternStorage_LoadFromBuffer(sector, 8, &loaded, &seq));
    assert(Pattern_Equals(&loaded, &p1) && seq == 1U);
    assert(PatternStorage_FindNextSlot(sector, 8) == 1U);

    /* Write slot 1 */
    const uint8_t d2[] = {0, 4, 8, 7, 6};
    Pattern_t p2 = make_pattern(d2, 5);
    PatternStorage_PackRecord(&sector[1], &p2, 2);
    assert(PatternStorage_LoadFromBuffer(sector, 8, &loaded, &seq));
    assert(Pattern_Equals(&loaded, &p2) && seq == 2U);
    assert(PatternStorage_FindNextSlot(sector, 8) == 2U);

    /* Bit-flip detection via software CRC32 */
    PatternFlashRecord_t corrupted = sector[1];
    corrupted.dots[0] ^= 0x01U;
    assert(!PatternStorage_ValidateRecord(&corrupted));

    /* Torn-write simulation on slot 2: words[1..7] written, magic (words[0]) still 0xFFFFFFFF */
    PatternStorage_PackRecord(&sector[2], &p1, 3);
    sector[2].magic = 0xFFFFFFFFUL;
    assert(!PatternStorage_IsSlotErased(&sector[2]));
    /* Load must skip torn slot 2 and return valid slot 1 */
    assert(PatternStorage_LoadFromBuffer(sector, 8, &loaded, &seq));
    assert(Pattern_Equals(&loaded, &p2) && seq == 2U);
    /* FindNextSlot must skip torn slot 2 and pick slot 3 */
    assert(PatternStorage_FindNextSlot(sector, 8) == 3U);

    printf("[PASS] test_storage_and_torn_write\n");
}

static void test_led_and_buzzer_outputs(void)
{
    const uint8_t d_good[] = {0, 1, 2, 5};
    const uint8_t d_bad[] = {0, 3, 6, 7};
    const uint8_t d_short[] = {0, 1, 2};
    Pattern_t p_good = make_pattern(d_good, 4);
    Pattern_t p_bad = make_pattern(d_bad, 4);
    Pattern_t p_short = make_pattern(d_short, 3);

    g_mock_pattern = p_good;
    g_mock_has_data = true;

    PatternFSM_t fsm;
    PatternFSM_Init(&fsm, mock_load, mock_save, 1000U);

    /* Normal idle state: all outputs off */
    LedStatusOut_t out = LedStatus_ComputeOutputs(&fsm, false, 1000U);
    assert(!out.green_on && !out.red_on && !out.buzzer_on);

    /* Wrong pattern -> 200ms short beep, red LED on */
    PatternFSM_OnPatternSubmitted(&fsm, &p_bad, 2000U);
    out = LedStatus_ComputeOutputs(&fsm, false, 2000U);
    assert(!out.green_on && out.red_on && out.buzzer_on);
    out = LedStatus_ComputeOutputs(&fsm, false, 2199U);
    assert(out.red_on && out.buzzer_on);
    out = LedStatus_ComputeOutputs(&fsm, false, 2200U);
    assert(out.red_on && !out.buzzer_on);

    /* Back-to-back short pattern during active error feedback starts fresh 200ms beep */
    PatternFSM_OnPatternSubmitted(&fsm, &p_short, 2400U);
    out = LedStatus_ComputeOutputs(&fsm, false, 2400U);
    assert(out.red_on && out.buzzer_on);
    out = LedStatus_ComputeOutputs(&fsm, false, 2600U);
    assert(!out.buzzer_on);

    /* Unlock -> silent, green LED on */
    PatternFSM_OnPatternSubmitted(&fsm, &p_good, 3000U);
    out = LedStatus_ComputeOutputs(&fsm, false, 3000U);
    assert(out.green_on && !out.red_on && !out.buzzer_on);
    PatternFSM_Tick(&fsm, 8000U);
    assert(fsm.state == PATTERN_STATE_LOCKED);

    /* 5th wrong attempt -> LOCKOUT: 1000ms long beep */
    for (int i = 0; i < 4; i++) {
        PatternFSM_OnPatternSubmitted(&fsm, &p_bad, 9000U + (uint32_t)i * 100U);
    }
    PatternFSM_OnPatternSubmitted(&fsm, &p_bad, 10000U);
    assert(fsm.state == PATTERN_STATE_LOCKOUT);
    assert(LedStatus_ComputeOutputs(&fsm, false, 10000U).buzzer_on);
    assert(LedStatus_ComputeOutputs(&fsm, false, 10999U).buzzer_on);
    assert(!LedStatus_ComputeOutputs(&fsm, false, 11000U).buzzer_on);

    /* Hardware override out of LOCKOUT stops long beep immediately */
    PatternFSM_OnLongPress3s(&fsm, 10500U);
    assert(!LedStatus_ComputeOutputs(&fsm, false, 10500U).buzzer_on);

    printf("[PASS] test_led_and_buzzer_outputs\n");
}

int main(void)
{
    test_pattern_logic();
    test_pattern_fsm();
    test_button_handler();
    test_storage_and_torn_write();
    test_led_and_buzzer_outputs();
    printf("ALL HOST UNIT TESTS PASSED!\n");
    return 0;
}
