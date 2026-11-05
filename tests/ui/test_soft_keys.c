#include "check.h"
#include "ui/soft_keys.h"
#include "ui_test_canvas.h"
#include "ui_test_theme.h"

enum {
    FOOTER_HEIGHT = 6
};

static Theme footed_theme(void)
{
    Theme theme = TEST_THEME;
    theme.metrics.footer_height = FOOTER_HEIGHT;
    return theme;
}

static const SoftKeys NO_KEYS = {{
    {STRING_COUNT, STRING_COUNT},
    {STRING_COUNT, STRING_COUNT},
    {STRING_COUNT, STRING_COUNT},
    {STRING_COUNT, STRING_COUNT},
    {STRING_COUNT, STRING_COUNT},
}};

static Rect cell(const Theme *theme, int index)
{
    Rect footer = theme_footer_area(theme);
    int left = footer.width * index / SOFT_KEY_COUNT;
    int right = footer.width * (index + 1) / SOFT_KEY_COUNT;
    return (Rect){left + 1, footer.y + 1, right - left - 1, footer.height - 1};
}

static void without_a_footer_nothing_is_drawn(void)
{
    Canvas canvas = ui_test_canvas();
    canvas_fill_rect(&canvas, (Rect){0, 0, TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT}, 0x1234);
    soft_keys_draw(&canvas, &TEST_THEME, &SOFT_KEYS_LIST, 0);
    CHECK(ui_test_area_has_only(&canvas, (Rect){0, 0, TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT},
                                0x1234));
}

static void the_footer_takes_its_rows_from_the_content(void)
{
    Theme theme = footed_theme();
    Rect content = theme_content_area(&theme);
    Rect footer = theme_footer_area(&theme);
    CHECK_EQUAL(TEST_SCREEN_HEIGHT - TEST_HEADER_HEIGHT - FOOTER_HEIGHT, content.height);
    CHECK_EQUAL(content.y + content.height, footer.y);
    CHECK_EQUAL(TEST_SCREEN_HEIGHT, footer.y + footer.height);
}

static void a_rule_separates_the_keys_from_the_content(void)
{
    Theme theme = footed_theme();
    Canvas canvas = ui_test_canvas();
    soft_keys_draw(&canvas, &theme, &NO_KEYS, 0);
    Rect footer = theme_footer_area(&theme);
    CHECK(ui_test_area_has_only(&canvas, (Rect){0, footer.y, TEST_SCREEN_WIDTH, 1},
                                theme.colors.divider));
}

static void an_empty_key_leaves_its_cell_blank(void)
{
    Theme theme = footed_theme();
    Canvas canvas = ui_test_canvas();
    soft_keys_draw(&canvas, &theme, &NO_KEYS, 0);
    CHECK(!ui_test_area_has_color(&canvas, cell(&theme, 0), theme.colors.soft_key_text));
}

static void a_label_is_drawn_in_its_own_cell(void)
{
    Theme theme = footed_theme();
    SoftKeys keys = NO_KEYS;
    keys.keys[SOFT_KEY_PLAY].label = STR_KEY_BACK;
    Canvas canvas = ui_test_canvas();
    soft_keys_draw(&canvas, &theme, &keys, 0);
    CHECK(ui_test_area_has_color(&canvas, cell(&theme, SOFT_KEY_PLAY), theme.colors.soft_key_text));
    CHECK(!ui_test_area_has_color(&canvas, cell(&theme, SOFT_KEY_VOLUME_DOWN),
                                  theme.colors.soft_key_text));
}

static void a_held_key_lights_its_cell(void)
{
    Theme theme = footed_theme();
    SoftKeys keys = NO_KEYS;
    keys.keys[SOFT_KEY_PLAY].label = STR_KEY_BACK;
    keys.keys[SOFT_KEY_BACK].label = STR_KEY_BACK;
    Canvas canvas = ui_test_canvas();
    soft_keys_draw(&canvas, &theme, &keys, 1u << SOFT_KEY_PLAY);
    CHECK(ui_test_area_has_color(&canvas, cell(&theme, SOFT_KEY_PLAY),
                                 theme.colors.selection_background));
    CHECK(!ui_test_area_has_color(&canvas, cell(&theme, SOFT_KEY_BACK),
                                  theme.colors.selection_background));
}

static void an_empty_key_stays_dark_when_held(void)
{
    Theme theme = footed_theme();
    Canvas canvas = ui_test_canvas();
    soft_keys_draw(&canvas, &theme, &NO_KEYS, 1u << SOFT_KEY_PLAY);
    CHECK(!ui_test_area_has_color(&canvas, cell(&theme, SOFT_KEY_PLAY),
                                  theme.colors.selection_background));
}

static void each_key_has_its_own_cell(void)
{
    CHECK_EQUAL(SOFT_KEY_VOLUME_DOWN, soft_key_index(KEY_VOLUME_DOWN));
    CHECK_EQUAL(SOFT_KEY_VOLUME_UP, soft_key_index(KEY_VOLUME_UP));
    CHECK_EQUAL(SOFT_KEY_PLAY, soft_key_index(KEY_PLAY));
    CHECK_EQUAL(SOFT_KEY_MENU, soft_key_index(KEY_MENU));
    CHECK_EQUAL(SOFT_KEY_BACK, soft_key_index(KEY_BACK));
    CHECK_EQUAL(-1, soft_key_index(KEY_POWER));
}

static void choosing_from_a_list_says_select(void)
{
    CHECK_EQUAL(STR_KEY_SELECT, SOFT_KEYS_CHOICE.keys[SOFT_KEY_PLAY].label);
    CHECK_EQUAL(STR_KEY_BACK, SOFT_KEYS_CHOICE.keys[SOFT_KEY_BACK].label);
}

static void a_message_only_offers_back_and_now_playing(void)
{
    CHECK_EQUAL(STRING_COUNT, SOFT_KEYS_MESSAGE.keys[SOFT_KEY_VOLUME_DOWN].label);
    CHECK_EQUAL(STRING_COUNT, SOFT_KEYS_MESSAGE.keys[SOFT_KEY_VOLUME_UP].label);
    CHECK_EQUAL(STRING_COUNT, SOFT_KEYS_MESSAGE.keys[SOFT_KEY_PLAY].label);
    CHECK_EQUAL(STR_KEY_BACK, SOFT_KEYS_MESSAGE.keys[SOFT_KEY_BACK].label);
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(without_a_footer_nothing_is_drawn),
        TEST_CASE(the_footer_takes_its_rows_from_the_content),
        TEST_CASE(a_rule_separates_the_keys_from_the_content),
        TEST_CASE(an_empty_key_leaves_its_cell_blank),
        TEST_CASE(a_label_is_drawn_in_its_own_cell),
        TEST_CASE(a_held_key_lights_its_cell),
        TEST_CASE(an_empty_key_stays_dark_when_held),
        TEST_CASE(each_key_has_its_own_cell),
        TEST_CASE(choosing_from_a_list_says_select),
        TEST_CASE(a_message_only_offers_back_and_now_playing),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
