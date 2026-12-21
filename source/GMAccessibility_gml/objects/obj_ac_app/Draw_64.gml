/// @desc The page
draw_clear(#18202a);
draw_set_font(fnt_ac_demo);
if (page == undefined) exit;
page.draw();
page.draw_more();
