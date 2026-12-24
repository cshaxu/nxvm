#include "lib/types/test_interface.h"
#include "kvm/window/geometry.h"


static void kvm_window_test_assert_inside(const lib_window_rect *inner, const lib_window_rect *outer)
{
    lib_test_assert(inner->left >= outer->left);
    lib_test_assert(inner->top >= outer->top);
    lib_test_assert(inner->right <= outer->right);
    lib_test_assert(inner->bottom <= outer->bottom);
}

static void kvm_window_test_check_stable_fit(void)
{
    static const lib_u32 sizes[][2] = {
        {640,480}, {720,400}, {1920,1080}, {480,640}, {1,4096}, {4096,1},
        {1,LIB_UINT32_MAX}, {LIB_UINT32_MAX,1}
    };
    for (lib_u32 i = 0; i < sizeof(sizes)/sizeof(sizes[0]); ++i) {
        for (lib_i32 w = 1; w <= 1100; w += 7) {
            for (lib_i32 h = 1; h <= 800; h += 11) {
                lib_i32 fw, fh, again_w, again_h;
                lib_test_assert(kvm_window_fit_aspect_size(w,h,sizes[i][0],sizes[i][1],&fw,&fh));
                lib_test_assert(fw > 0 && fw <= w && fh > 0 && fh <= h);
                lib_test_assert(kvm_window_fit_aspect_size(fw,fh,sizes[i][0],sizes[i][1],&again_w,&again_h));
                lib_test_assert(again_w == fw && again_h == fh);
            }
        }
    }
    for (lib_i32 edge = LIB_WINDOW_EDGE_LEFT; edge <= LIB_WINDOW_EDGE_BOTTOMRIGHT; ++edge) {
        lib_window_rect rect = {10,20,1027,810};
        lib_i32 w,h;
        kvm_window_constrain_sizing(&rect,(lib_window_edge)edge,16,39,640,480);
        lib_test_assert(kvm_window_fit_aspect_size(rect.right-rect.left-16,
            rect.bottom-rect.top-39,640,480,&w,&h));
        lib_test_assert(w == rect.right-rect.left-16 && h == rect.bottom-rect.top-39);
    }
    {
        lib_i32 w,h;
        lib_test_assert(kvm_window_fit_aspect_size(1001,751,640,480,&w,&h));
        lib_test_assert(w == 1001 && h == 751);
        lib_test_assert(!kvm_window_fit_aspect_size(0,751,640,480,&w,&h));
        lib_test_assert(!kvm_window_fit_aspect_size(1001,751,0,480,&w,&h));
    }
}

static void kvm_window_test_check_resize_edges(void)
{
    for (lib_u32 edge=LIB_WINDOW_EDGE_LEFT;edge<=LIB_WINDOW_EDGE_BOTTOMRIGHT;++edge) {
        lib_window_rect r={10,20,826,749};
        kvm_window_constrain_sizing(&r,(lib_window_edge)edge,16,29,640,480);
        lib_i32 w=r.right-r.left-16,h=r.bottom-r.top-29;
        lib_test_assert((edge==LIB_WINDOW_EDGE_LEFT || edge==LIB_WINDOW_EDGE_RIGHT) ?
            (w==800 && h==600) : (w==934 && h==700));
        lib_i32 fitted_w,fitted_h;
        lib_test_assert(kvm_window_fit_aspect_size(w,h,640,480,&fitted_w,&fitted_h));
        lib_test_assert(fitted_w==w && fitted_h==h);
        lib_test_assert((edge==LIB_WINDOW_EDGE_LEFT || edge==LIB_WINDOW_EDGE_TOPLEFT || edge==LIB_WINDOW_EDGE_BOTTOMLEFT) ? r.right==826 : r.left==10);
        lib_test_assert((edge==LIB_WINDOW_EDGE_TOP || edge==LIB_WINDOW_EDGE_TOPLEFT || edge==LIB_WINDOW_EDGE_TOPRIGHT) ? r.bottom==749 : r.top==20);
    }
}

static void kvm_window_test_check_cursor_geometry(void)
{
    kvm_types_window_frame_storage text = {0};
    lib_window_rect display = {0, 0, 640, 410}, cursor;
    lib_test_assert(kvm_base_window_frame_prepare_text(&text, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_types_text_frame *base = text.data.text;
    base->cursor_mode = KVM_TYPES_CURSOR_HOST;
    base->cursor[0] = (kvm_types_text_cursor_span){14u, 2u};
    const lib_u32 heights[] = {16u, 0u};
    for (lib_size i = 0; i < sizeof(heights) / sizeof(heights[0]); ++i) {
        base->font_height = heights[i];
        for (lib_i32 row = 0; row < 25; ++row) {
            base->cursor_row = row;
            lib_test_assert(kvm_window_cursor_rect(&text.frame, &display, &cursor));
            lib_test_assert(cursor.top >= row * 410 / 25);
            lib_test_assert(cursor.bottom == (row + 1) * 410 / 25);
            lib_test_assert(cursor.bottom - cursor.top <= 3);
        }
        lib_test_assert(cursor.top == 407 && cursor.bottom == 410);
    }
    base->font_height = 16u;
    base->text_columns = base->text_rows = 1u;
    base->cursor_row = 0;
    display = (lib_window_rect){10, 20, 18, 36};
    for (lib_u32 top = 0; top < 16; ++top) {
        base->cursor[0] = (kvm_types_text_cursor_span){top, 1u};
        lib_test_assert(kvm_window_cursor_rect(&text.frame, &display, &cursor));
        lib_test_assert(cursor.top == 20 + (lib_i32)top && cursor.bottom == 21 + (lib_i32)top);
    }
    display.bottom = 52;
    const struct {
        lib_u32 font_height;
        kvm_types_text_cursor_span span;
        lib_i32 top, bottom;
    } scaled[] = {
        {16u, {4u, 4u}, 28, 36},
        {16u, {15u, 241u}, 50, 52},
        {16u, {0u, LIB_UINT32_MAX}, 20, 52},
        {0u, {0u, LIB_UINT32_MAX}, 20, 52}
    };
    base->cursor[0] = (kvm_types_text_cursor_span){16u, 241u};
    lib_test_assert(!kvm_window_cursor_rect(&text.frame, &display, &cursor));
    for (lib_size i = 0; i < sizeof(scaled) / sizeof(scaled[0]); ++i) {
        base->font_height = scaled[i].font_height;
        base->cursor[0] = scaled[i].span;
        lib_test_assert(kvm_window_cursor_rect(&text.frame, &display, &cursor));
        lib_test_assert(cursor.top == scaled[i].top && cursor.bottom == scaled[i].bottom);
    }
    lib_window_rect spans[2];
    base->cursor[0] = (kvm_types_text_cursor_span){12u, 4u};
    base->cursor[1] = (kvm_types_text_cursor_span){0u, 2u};
    display = (lib_window_rect){0, 0, 8, 16};
    lib_test_assert(kvm_window_cursor_rects(&text.frame, &display, spans) == 2u);
    lib_test_assert(spans[0].top == 0 && spans[0].bottom == 2 &&
        spans[1].top == 12 && spans[1].bottom == 16);
    display.bottom = 1;
    lib_test_assert(kvm_window_cursor_rects(&text.frame, &display, spans) == 1u);
    lib_test_assert(spans[0].top == 0 && spans[0].bottom == 1);
    kvm_base_window_frame_release(&text);
}

int main(void)
{
    kvm_window_test_check_cursor_geometry();
    lib_window_rect work_area = { 0, 0, 1920, 1080 };
    lib_window_rect fitted;
    kvm_window_test_check_stable_fit();
    kvm_window_test_check_resize_edges();
    {
        lib_window_rect source = {50000, 60000, 70000, 80000};
        lib_window_rect display = {10, 20, 100010, 100020}, mapped;
        kvm_window_map_dirty_rect(&source, &display, 100000u, 100000u, &mapped);
        lib_test_assert(mapped.left == 50010 && mapped.top == 60020 &&
            mapped.right == 70010 && mapped.bottom == 80020);
    }

    lib_test_assert(kvm_window_fit_outer_rect(&work_area, 680, 560, &fitted));
    lib_test_assert(fitted.right - fitted.left == 680);
    lib_test_assert(fitted.bottom - fitted.top == 560);
    kvm_window_test_assert_inside(&fitted, &work_area);

    work_area.right = 600;
    work_area.bottom = 900;
    lib_test_assert(kvm_window_fit_outer_rect(&work_area, 680, 560, &fitted));
    lib_test_assert(fitted.right - fitted.left == 600);
    lib_test_assert(fitted.bottom - fitted.top == 495);
    kvm_window_test_assert_inside(&fitted, &work_area);

    work_area.left = 100;
    work_area.top = 50;
    work_area.right = 1700;
    work_area.bottom = 450;
    lib_test_assert(kvm_window_fit_outer_rect(&work_area, 680, 560, &fitted));
    lib_test_assert(fitted.right - fitted.left == 486);
    lib_test_assert(fitted.bottom - fitted.top == 400);
    kvm_window_test_assert_inside(&fitted, &work_area);

    work_area.left = 0;
    work_area.top = 0;
    work_area.right = 600;
    work_area.bottom = 500;
    {
        lib_i32 client_width;
        lib_i32 client_height;
        lib_test_assert(kvm_window_fit_client_size(&work_area, 16, 39, 640, 480,
            &client_width, &client_height));
        lib_test_assert(client_width == 584);
        lib_test_assert(client_height == 438);
        lib_test_assert(client_width + 16 <= work_area.right - work_area.left);
        lib_test_assert(client_height + 39 <= work_area.bottom - work_area.top);
    }
    {
        lib_i32 client_width;
        lib_i32 client_height;

        lib_test_assert(kvm_window_fit_aspect_size(1920, 1041, 640, 480,
            &client_width, &client_height));
        lib_test_assert(client_width == 1388);
        lib_test_assert(client_height == 1041);
        lib_test_assert(client_width <= 1920);
        lib_test_assert(client_height <= 1041);

        lib_test_assert(kvm_window_fit_aspect_size(600, 900, 640, 480,
            &client_width, &client_height));
        lib_test_assert(client_width == 600);
        lib_test_assert(client_height == 450);
        lib_test_assert(client_width <= 600);
        lib_test_assert(client_height <= 900);
    }
    return 0;
}
