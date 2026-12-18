#include "simple_logger.h"

#include "gf2d_font.h"

#include "ui.h"

void ui_text(const char* text, float x, float y, GFC_Color color)
{
    gf2d_font_draw_line_tag((char*)text, FT_Score, color, gfc_vector2d(x,y));
}
