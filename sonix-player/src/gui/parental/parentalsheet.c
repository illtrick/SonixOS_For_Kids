#include "parentalsheet.h"

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/lang.h"

#define BUTTON_H 68
#define SIDE_PAD 30
#define TOP_PAD 40
#define BODY_GAP 22
// For the languages that need a line or two more than the page has.
#define TIGHT_TOP_PAD 16
#define TIGHT_GAP 14

static lv_obj_t *add_label(lv_obj_t *parent, const lv_font_t *font, lv_style_t *style) {
	lv_obj_t *label = lv_label_create(parent);
	lv_label_set_text(label, "");
	lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(label, lv_pct(100));
	lv_obj_add_style(label, style, 0);
	lv_obj_set_style_text_font(label, font, 0);
	lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
	return label;
}

lv_obj_t *parentalsheet_button(lv_obj_t *parent, bool accent, lv_event_cb_t cb, lv_obj_t **label_out) {
	lv_obj_t *button = lv_btn_create(parent);
	lv_obj_set_size(button, lv_pct(100), BUTTON_H);
	lv_obj_add_style(button, accent ? &theme_style_accent_bg : &theme_style_card_pressed, 0);
	lv_obj_set_style_radius(button, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(button, 0, 0);
	lv_obj_set_style_border_width(button, 0, 0);
	lv_obj_add_event_cb(button, cb, LV_EVENT_CLICKED, NULL);

	lv_obj_t *label = lv_label_create(button);
	lv_label_set_text(label, "");
	if (accent) {
		lv_obj_set_style_text_color(label, lv_color_white(), 0);
	} else {
		lv_obj_add_style(label, &theme_style_text, 0);
	}
	lv_obj_set_style_text_font(label, &font_ui_24, 0);
	lv_obj_center(label);
	*label_out = label;
	return button;
}

void parentalsheet_build(parentalsheet_t *sheet, lv_obj_t *parent, const lv_image_dsc_t *glyph,
						 lv_event_cb_t on_button) {
	lv_obj_set_style_pad_hor(parent, SIDE_PAD, 0);
	lv_obj_set_style_pad_top(parent, 0, 0);
	lv_obj_set_style_pad_bottom(parent, SIDE_PAD, 0);
	lv_obj_set_style_pad_row(parent, BODY_GAP, 0);
	lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	sheet->body = lv_obj_create(parent);
	lv_obj_set_width(sheet->body, lv_pct(100));
	lv_obj_set_flex_grow(sheet->body, 1);
	lv_obj_set_style_bg_opa(sheet->body, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(sheet->body, 0, 0);
	lv_obj_set_style_pad_all(sheet->body, 0, 0);
	lv_obj_set_style_pad_top(sheet->body, TOP_PAD, 0);
	lv_obj_set_style_pad_row(sheet->body, BODY_GAP, 0);
	lv_obj_set_flex_flow(sheet->body, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(sheet->body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_scroll_dir(sheet->body, LV_DIR_VER);

	sheet->glyph = lv_image_create(sheet->body);
	lv_image_set_src(sheet->glyph, glyph);
	lv_obj_set_style_image_recolor_opa(sheet->glyph, LV_OPA_COVER, 0);

	sheet->title = add_label(sheet->body, &font_ui_32, &theme_style_text);
	sheet->text = add_label(sheet->body, &font_ui_22, &theme_style_text_dim);

	lv_obj_t *card = lv_obj_create(sheet->body);
	lv_obj_set_size(card, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, 12, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_hor(card, 12, 0);
	lv_obj_set_style_pad_ver(card, 20, 0);
	lv_obj_set_style_pad_row(card, 6, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	sheet->caption = add_label(card, &font_ui_22, &theme_style_text_dim);
	sheet->code = add_label(card, &font_ui_64_bold, &theme_style_text);

	sheet->note = add_label(sheet->body, &font_ui_22, &theme_style_text_dim);
	sheet->button = parentalsheet_button(parent, true, on_button, &sheet->button_label);
}

void parentalsheet_words(parentalsheet_t *sheet, const char *title, const char *text, const char *caption,
						 const char *note, const char *button) {
	// Hand-set, so painted again on every showing for an accent changed since.
	lv_obj_set_style_image_recolor(sheet->glyph, theme()->accent, 0);
	lv_label_set_text(sheet->title, tr(title));
	lv_label_set_text(sheet->text, tr(text));
	lv_label_set_text(sheet->caption, caption ? tr(caption) : "");
	lv_obj_set_hidden(sheet->caption, caption == NULL);
	lv_label_set_text(sheet->note, tr(note));
	lv_label_set_text(sheet->button_label, tr(button));
	lv_obj_scroll_to_y(sheet->body, 0, LV_ANIM_OFF);
	lv_obj_set_style_pad_top(sheet->body, TOP_PAD, 0);
	lv_obj_set_style_pad_row(sheet->body, BODY_GAP, 0);
	lv_obj_update_layout(sheet->body);
	if (lv_obj_get_scroll_bottom(sheet->body) > 0) {
		lv_obj_set_style_pad_top(sheet->body, TIGHT_TOP_PAD, 0);
		lv_obj_set_style_pad_row(sheet->body, TIGHT_GAP, 0);
	}
}
