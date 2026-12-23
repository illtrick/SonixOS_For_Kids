#ifndef PARENTALSHEET_H
#define PARENTALSHEET_H

#include "lvgl/lvgl.h"

// The page that shows the recovery code: a glyph, a heading, a sentence, a card
// with the code in large figures, another sentence, and one button at the
// bottom that is the only way on.
//
// The words between the glyph and the button scroll when a long language or
// large text needs more than the page has; the button never moves.
typedef struct {
	lv_obj_t *glyph;
	lv_obj_t *body;
	lv_obj_t *title;
	lv_obj_t *text;
	lv_obj_t *code;
	lv_obj_t *note;
	lv_obj_t *button;
	lv_obj_t *button_label;
} parentalsheet_t;

// Fills `parent`, which has its size already, and takes over its layout.
void parentalsheet_build(parentalsheet_t *sheet, lv_obj_t *parent, const lv_image_dsc_t *glyph, lv_event_cb_t on_button);

// The words, as language tags. Called each time the page is shown, so they are
// in the language of the moment.
void parentalsheet_words(parentalsheet_t *sheet, const char *title, const char *text, const char *note, const char *button);

// The wide accent button of these pages, 68 px high. With `accent` false it is
// the quiet one.
lv_obj_t *parentalsheet_button(lv_obj_t *parent, bool accent, lv_event_cb_t cb, lv_obj_t **label_out);

#endif /* PARENTALSHEET_H */
