#pragma clang section text=".text147" rodata=".rodata147"
#include "native_layout72.h"

typedef unsigned long P;
typedef unsigned U;
extern P ui_base50(void);
extern P create_menu_widget(P, P, const char *, U, const char *);

enum {
    ANANKE_SAVE_VIEW_MAIN = 0u,
    ANANKE_SAVE_VIEW_BACKUP = 1u,
    ANANKE_SAVE_VIEW_RESULT = 2u
};

enum {
    ANANKE_JNI_EXCEPTION_CLEAR = 17,
    ANANKE_JNI_DELETE_LOCAL_REF = 23,
    ANANKE_JNI_CALL_STATIC_OBJECT_A = 116,
    ANANKE_JNI_CALL_STATIC_VOID_A = 143,
    ANANKE_JNI_GET_STRING_UTF = 169,
    ANANKE_JNI_RELEASE_STRING_UTF = 170,
    ANANKE_JNI_EXCEPTION_CHECK = 228
};

#define ANANKE_SAVE_MAGIC 0x414e5356u /* "ANSV" */
typedef struct {
    U magic;
    U open;
    U view;
    U waiting_saf;
    U can_reload;
    U reserved;
    P scene;
    P kernel;
    P form;
    char body_text[1024];
    char hint_text[256];
} AnankeSaveUiState;

_Static_assert(sizeof(AnankeSaveUiState) <= 0x1000u, "ananke save UI state reservation");

typedef struct { P env, klass, method; } AnankeJniInfo;

static P clean_ptr(P p) { return p & 0x00fffffffffffffful; }
static P rd_ptr(P p, U off) { return p ? *(P *)(clean_ptr(p) + off) : 0; }
static P child_node(P p, const char *id, P b) { return p ? ((P (*)(P, const char *))(b + 0x2e51c4))(p, id) : 0; }
static void set_visible(P p, int yes, P b) { if (p) ((void (*)(P, int))(b + 0x2e5740))(p, yes); }
static void set_img_tex(P w, const char *path, P b) {
    if (!w || !path) return;
    ((void (*)(P, const char *))(b + 0x2ea954))(w, "");
    ((void (*)(P, const char *))(b + 0x2ea57c))(w, path);
    ((void (*)(P, unsigned))(b + 0x2ea92c))(w, 7u);
}
static void set_btn_tex(P btn, const char *normal, const char *pressed, P b) {
    if (!btn || !normal) return;
    *(unsigned *)(clean_ptr(btn) + 0x198) = 7u;
    ((void (*)(P, const char *, const char *, const char *))(b + 0x2e19d0))(
        btn, normal, pressed ? pressed : normal, 0);
}
static void set_size_px(P p, float w, float h, P b) { if (p) ((void (*)(P, float, float))(b + 0x2e5ce8))(p, w, h); }
static void set_margins4(P p, float l, float t, float r, float bo, P b) {
    if (!p) return;
    float m[4] = {l, t, r, bo};
    ((void (*)(P, const float *))(b + 0x2e4e64))(p, m);
}
static void set_box(P p, float x, float y, float w, float h, P b) {
    if (!p) return;
    ((void (*)(P, int))(b + 0x2e5c1c))(p, 0);
    ((void (*)(P, int))(b + 0x2e5c68))(p, 2);
    set_margins4(p, x, y, 0.f, 0.f, b);
    set_size_px(p, w, h, b);
}
static void set_label_text(P label, const char *s, P b) {
    if (label && *(P *)label == b + 0x8d1f28) {
        ((void (*)(P, const char *))(b + 0x2eb868))(label, s ? s : "");
    }
}
static void set_button_label(P btn, const char *s, P b) {
    if (!btn) return;
    set_label_text(rd_ptr(btn, 0x120), s, b);
}

static const char *sso_read(P p, U *len) {
    unsigned char flags = *(const unsigned char *)p;
    if (flags & 1) {
        if (len) *len = (U)*(const P *)(p + 8);
        return (const char *)clean_ptr(*(const P *)(p + 16));
    }
    if (len) *len = (U)(flags >> 1);
    return (const char *)(p + 1);
}

static int node_same_id(P node, const char *id) {
    U n = 0;
    const char *s = sso_read(node + 0x10, &n);
    U i = 0;
    if (!s || !id) return 0;
    while (i < n && id[i] && s[i] == id[i]) i++;
    return i == n && !id[i];
}

static void bind_replace(P scene, const char *id, void (*cb)(P, P, P), P b) {
    P node = rd_ptr(scene, 0x80);
    for (U seen = 0; node && seen < 4096u; seen++, node = rd_ptr(node, 0)) {
        if (node_same_id(node, id)) {
            *(P *)(node + 0x28) = (P)cb;
            return;
        }
    }
    ((void (*)(P, int, const char *, void (*)(P, P, P)))(b + 0x1e5ba0))(scene, 0, id, cb);
}

static AnankeSaveUiState *save_state(P b) {
    AnankeSaveUiState *s = (AnankeSaveUiState *)(b + JL_ANANKE_SAVE_UI);
    if (s->magic != ANANKE_SAVE_MAGIC) {
        unsigned char *raw = (unsigned char *)s;
        for (U i = 0; i < sizeof(*s); i++) raw[i] = 0;
        s->magic = ANANKE_SAVE_MAGIC;
    }
    return s;
}

static void copy_str(char *dst, U cap, const char *src) {
    if (!dst || !cap) return;
    U i = 0;
    if (src) {
        while (src[i] && i + 1 < cap) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = 0;
}

static void jni_call_string(P b, const char *method, char *out, U out_cap) {
    if (out && out_cap) out[0] = 0;
    AnankeJniInfo j = {0, 0, 0};
    if (!((int (*)(AnankeJniInfo *, const char *, const char *, const char *))(b + 0x300a00))(
            &j, "cn/lucian/ananke/game/AnankeSaveSafBridge", method, "()Ljava/lang/String;")
        || !j.env || !j.klass || !j.method) {
        return;
    }
    P *fn = *(P **)j.env;
    unsigned char (*exc_check)(P) = (void *)fn[ANANKE_JNI_EXCEPTION_CHECK];
    void (*exc_clear)(P) = (void *)fn[ANANKE_JNI_EXCEPTION_CLEAR];
    void (*del_ref)(P, P) = (void *)fn[ANANKE_JNI_DELETE_LOCAL_REF];

    P jstr = ((P (*)(P, P, P, const void *))fn[ANANKE_JNI_CALL_STATIC_OBJECT_A])(j.env, j.klass, j.method, 0);
    if (exc_check(j.env)) {
        exc_clear(j.env);
        del_ref(j.env, j.klass);
        return;
    }
    if (jstr) {
        const char *utf = ((const char *(*)(P, P, unsigned char *))fn[ANANKE_JNI_GET_STRING_UTF])(j.env, jstr, 0);
        if (utf) {
            copy_str(out, out_cap, utf);
            ((void (*)(P, P, const char *))fn[ANANKE_JNI_RELEASE_STRING_UTF])(j.env, jstr, utf);
        }
        del_ref(j.env, jstr);
    }
    del_ref(j.env, j.klass);
}

static int jni_call_void(P b, const char *method) {
    AnankeJniInfo j = {0, 0, 0};
    if (!((int (*)(AnankeJniInfo *, const char *, const char *, const char *))(b + 0x300a00))(
            &j, "cn/lucian/ananke/game/AnankeSaveSafBridge", method, "()V")
        || !j.env || !j.klass || !j.method) {
        return 0;
    }
    P *fn = *(P **)j.env;
    unsigned char (*exc_check)(P) = (void *)fn[ANANKE_JNI_EXCEPTION_CHECK];
    void (*exc_clear)(P) = (void *)fn[ANANKE_JNI_EXCEPTION_CLEAR];
    void (*del_ref)(P, P) = (void *)fn[ANANKE_JNI_DELETE_LOCAL_REF];

    ((void (*)(P, P, P, const void *))fn[ANANKE_JNI_CALL_STATIC_VOID_A])(j.env, j.klass, j.method, 0);
    int ok = 1;
    if (exc_check(j.env)) {
        exc_clear(j.env);
        ok = 0;
    }
    del_ref(j.env, j.klass);
    return ok;
}

static int is_form_main(P form) {
    if (!form) return 0;
    U n = 0;
    const char *id = sso_read(form + 0xd0, &n);
    static const char target[] = "form_main";
    if (!id || n != 9u) return 0;
    for (U i = 0; i < 9u; i++) if (id[i] != target[i]) return 0;
    return 1;
}

static void layout_save_modal(AnankeSaveUiState *s, P form, float vw, float vh, P b) {
    P overlay = child_node(form, "ananke_save_overlay", b);
    if (!overlay) return;
    if (!s->open) {
        set_visible(overlay, 0, b);
        set_size_px(overlay, 0.f, 0.f, b);
        return;
    }
    set_visible(overlay, 1, b);
    set_box(overlay, 0.f, 0.f, vw, vh, b);

    P backdrop = child_node(overlay, "ananke_save_backdrop", b);
    set_box(backdrop, 0.f, 0.f, vw, vh, b);
    set_box(child_node(overlay, "ananke_save_dim", b), 0.f, 0.f, vw, vh, b);

    const float *safe = (const float *)(b + 0x94f888);
    float uw = vw - safe[0] - safe[2];
    float uh = vh - safe[1] - safe[3];
    if (uw < 320.f) uw = vw;
    if (uh < 240.f) uh = vh;

    float sc = uw / 980.f;
    if (uh / 640.f < sc) sc = uh / 640.f;
    if (sc > vh / 720.f) sc = vh / 720.f;
    if (sc < 0.35f) sc = 0.35f;

    float win_w = 880.f * sc;
    float win_h = 540.f * sc;
    float win_x = safe[0] + (uw - win_w) * 0.5f;
    float win_y = safe[1] + (uh - win_h) * 0.5f;

    P win = child_node(overlay, "ananke_save_win", b);
    set_box(win, win_x, win_y, win_w, win_h, b);
    set_box(child_node(win, "ananke_save_win_bg", b), 0.f, 0.f, win_w, win_h, b);
    set_box(child_node(win, "ananke_save_win_block", b), 0.f, 0.f, win_w, win_h, b);

    float bar_w = 420.f * sc, bar_h = 68.f * sc;
    set_box(child_node(win, "ananke_save_title_bar", b), (win_w - bar_w) * 0.5f, 18.f * sc, bar_w, bar_h, b);
    set_box(child_node(win, "ananke_save_title", b), (win_w - bar_w) * 0.5f, 18.f * sc, bar_w, bar_h, b);
    set_box(child_node(win, "ananke_save_close", b), win_w - 76.f * sc, 20.f * sc, 56.f * sc, 56.f * sc, b);

    set_box(child_node(win, "ananke_save_card_bg", b), 44.f * sc, 106.f * sc, win_w - 88.f * sc, 240.f * sc, b);
    set_box(child_node(win, "ananke_save_body", b), 68.f * sc, 126.f * sc, win_w - 136.f * sc, 204.f * sc, b);
    set_box(child_node(win, "ananke_save_hint", b), 56.f * sc, 360.f * sc, win_w - 112.f * sc, 54.f * sc, b);

    float btn_y = 434.f * sc;
    float btn_h = 72.f * sc;
    if (s->view == ANANKE_SAVE_VIEW_MAIN) {
        float bw = 280.f * sc;
        set_box(child_node(win, "ananke_save_btn_export", b), 116.f * sc, btn_y, bw, btn_h, b);
        set_box(child_node(win, "ananke_save_btn_import", b), win_w - 116.f * sc - bw, btn_y, bw, btn_h, b);
    } else if (s->view == ANANKE_SAVE_VIEW_BACKUP) {
        set_box(child_node(win, "ananke_save_btn_back", b), 52.f * sc, btn_y, 160.f * sc, btn_h, b);
        set_box(child_node(win, "ananke_save_btn_skip_go", b), 232.f * sc, btn_y, 260.f * sc, btn_h, b);
        set_box(child_node(win, "ananke_save_btn_backup_go", b), 512.f * sc, btn_y, 316.f * sc, btn_h, b);
    } else {
        if (s->can_reload) {
            float bw = 270.f * sc;
            set_box(child_node(win, "ananke_save_btn_done", b), 126.f * sc, btn_y, bw, btn_h, b);
            set_box(child_node(win, "ananke_save_btn_reload", b), win_w - 126.f * sc - bw, btn_y, bw, btn_h, b);
        } else {
            float bw = 280.f * sc;
            set_box(child_node(win, "ananke_save_btn_done", b), (win_w - bw) * 0.5f, btn_y, bw, btn_h, b);
        }
    }
}

static void refresh_save_modal(AnankeSaveUiState *s, P b) {
    if (!s->form) return;
    P overlay = child_node(s->form, "ananke_save_overlay", b);
    if (!overlay) return;
    P win = child_node(overlay, "ananke_save_win", b);

    set_label_text(child_node(win, "ananke_save_title", b),
                   s->view == ANANKE_SAVE_VIEW_BACKUP ? "导入前备份" :
                   (s->view == ANANKE_SAVE_VIEW_RESULT ? "存档操作结果" : "本地存档"), b);

    if (s->view == ANANKE_SAVE_VIEW_MAIN) {
        set_label_text(child_node(win, "ananke_save_body", b), s->body_text, b);
        set_label_text(child_node(win, "ananke_save_hint", b), "通过系统文件选择器导出或导入，不固定写死路径。", b);
    } else if (s->view == ANANKE_SAVE_VIEW_BACKUP) {
        set_label_text(child_node(win, "ananke_save_body", b),
                       "导入将覆盖当前存档，请先选择路径备份当前存档。\n\n支持格式：\n· 完整存档包 (.zip)\n· ANANKE 全解锁测试档 / 存档描述 (.zip / .json)", b);
        set_label_text(child_node(win, "ananke_save_hint", b), "建议优先使用「选择路径备份并继续」，避免进度丢失。", b);
    } else {
        set_label_text(child_node(win, "ananke_save_body", b), s->body_text, b);
        set_label_text(child_node(win, "ananke_save_hint", b), s->hint_text, b);
    }

    set_visible(child_node(win, "ananke_save_btn_export", b), s->view == ANANKE_SAVE_VIEW_MAIN, b);
    set_visible(child_node(win, "ananke_save_btn_import", b), s->view == ANANKE_SAVE_VIEW_MAIN, b);
    set_visible(child_node(win, "ananke_save_btn_backup_go", b), s->view == ANANKE_SAVE_VIEW_BACKUP, b);
    set_visible(child_node(win, "ananke_save_btn_skip_go", b), s->view == ANANKE_SAVE_VIEW_BACKUP, b);
    set_visible(child_node(win, "ananke_save_btn_back", b), s->view == ANANKE_SAVE_VIEW_BACKUP, b);
    set_visible(child_node(win, "ananke_save_btn_reload", b), s->view == ANANKE_SAVE_VIEW_RESULT && s->can_reload, b);
    set_visible(child_node(win, "ananke_save_btn_done", b), s->view == ANANKE_SAVE_VIEW_RESULT, b);

    set_button_label(child_node(win, "ananke_save_btn_done", b), s->can_reload ? "稍后返回" : "返回", b);

    if (s->kernel) {
        const int *view = ((const int *(*)(P))(b + 0x1dd9ec))(s->kernel);
        float vw = view && view[0] > 0 ? (float)view[0] : 1280.f;
        float vh = view && view[1] > 0 ? (float)view[1] : 720.f;
        layout_save_modal(s, s->form, vw, vh, b);
    }
}

static void save_noop(P k, P e, P sc) { (void)k; (void)e; (void)sc; }

static void ensure_modal_created(P form, P b) {
    if (child_node(form, "ananke_save_overlay", b)) return;
    static const char xml[] =
        "<GroupBox id='ananke_save_overlay' halign='left' valign='top' visible='false' z='400'>"
        "<Button id='ananke_save_backdrop' halign='left' valign='top' normalimage=''>"
        "<Image id='ananke_save_dim' halign='left' valign='top' image='block.png' drawmode='stretch' color='0,0,0,175' touch='false'/>"
        "</Button>"
        "<GroupBox id='ananke_save_win' halign='left' valign='top'>"
        "<Button id='ananke_save_win_block' halign='left' valign='top' normalimage=''/>"
        "<Image id='ananke_save_win_bg' texture='image/ananke/ui/panel_parchment_9s.png' drawmode='stretch' touch='false'/>"
        "<Image id='ananke_save_title_bar' texture='image/ananke/ui/title_bar_3s.png' drawmode='stretch' touch='false'/>"
        "<Label id='ananke_save_title' string='本地存档' font='font_heading135_3' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/>"
        "<Button id='ananke_save_close' normaltexture='image/ananke/ui/icon_close.png' pressedtexture='image/ananke/ui/icon_close.png' drawmode='stretch' darkpressed='true'/>"
        "<Image id='ananke_save_card_bg' texture='image/ananke/ui/slot_equip_9s.png' drawmode='stretch' touch='false'/>"
        "<Label id='ananke_save_body' string='' font='font_text_2' color='#3A2416' multiline='true' htextalign='left' vtextalign='top' touch='false'/>"
        "<Label id='ananke_save_hint' string='' font='font_text_1' color='#7A2620' multiline='true' htextalign='center' vtextalign='center' touch='false'/>"
        "<Button id='ananke_save_btn_export' normaltexture='image/ananke/ui/btn_blue_normal.png' pressedtexture='image/ananke/ui/btn_blue_pressed.png' drawmode='stretch' darkpressed='true'>"
        "<Label string='提取存档' font='font_text_3' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/></Button>"
        "<Button id='ananke_save_btn_import' normaltexture='image/ananke/ui/btn_red_normal.png' pressedtexture='image/ananke/ui/btn_red_pressed.png' drawmode='stretch' darkpressed='true'>"
        "<Label string='导入存档' font='font_text_3' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/></Button>"
        "<Button id='ananke_save_btn_back' normaltexture='image/ananke/ui/btn_blue_normal.png' pressedtexture='image/ananke/ui/btn_blue_pressed.png' drawmode='stretch' darkpressed='true'>"
        "<Label string='返回' font='font_text_2' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/></Button>"
        "<Button id='ananke_save_btn_skip_go' normaltexture='image/ananke/ui/btn_blue_normal.png' pressedtexture='image/ananke/ui/btn_blue_pressed.png' drawmode='stretch' darkpressed='true'>"
        "<Label string='跳过备份直接导入' font='font_text_2' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/></Button>"
        "<Button id='ananke_save_btn_backup_go' normaltexture='image/ananke/ui/btn_red_normal.png' pressedtexture='image/ananke/ui/btn_red_pressed.png' drawmode='stretch' darkpressed='true'>"
        "<Label string='选择路径备份并继续' font='font_text_2' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/></Button>"
        "<Button id='ananke_save_btn_reload' normaltexture='image/ananke/ui/btn_red_normal.png' pressedtexture='image/ananke/ui/btn_red_pressed.png' drawmode='stretch' darkpressed='true'>"
        "<Label string='立即重载' font='font_text_3' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/></Button>"
        "<Button id='ananke_save_btn_done' normaltexture='image/ananke/ui/btn_blue_normal.png' pressedtexture='image/ananke/ui/btn_blue_pressed.png' drawmode='stretch' darkpressed='true'>"
        "<Label string='返回' font='font_text_3' color='#F4E8CE' htextalign='center' vtextalign='center' touch='false'/></Button>"
        "</GroupBox></GroupBox>";
    create_menu_widget(form, b, xml, sizeof(xml), "GroupBox");
    set_img_tex(child_node(form, "ananke_save_win_bg", b), "image/ananke/ui/panel_parchment_9s.png", b);
    set_img_tex(child_node(form, "ananke_save_title_bar", b), "image/ananke/ui/title_bar_3s.png", b);
    set_img_tex(child_node(form, "ananke_save_card_bg", b), "image/ananke/ui/slot_equip_9s.png", b);
    set_btn_tex(child_node(form, "ananke_save_close", b), "image/ananke/ui/icon_close.png", "image/ananke/ui/icon_close.png", b);
    set_btn_tex(child_node(form, "ananke_save_btn_export", b), "image/ananke/ui/btn_blue_normal.png", "image/ananke/ui/btn_blue_pressed.png", b);
    set_btn_tex(child_node(form, "ananke_save_btn_import", b), "image/ananke/ui/btn_red_normal.png", "image/ananke/ui/btn_red_pressed.png", b);
    set_btn_tex(child_node(form, "ananke_save_btn_back", b), "image/ananke/ui/btn_blue_normal.png", "image/ananke/ui/btn_blue_pressed.png", b);
    set_btn_tex(child_node(form, "ananke_save_btn_skip_go", b), "image/ananke/ui/btn_blue_normal.png", "image/ananke/ui/btn_blue_pressed.png", b);
    set_btn_tex(child_node(form, "ananke_save_btn_backup_go", b), "image/ananke/ui/btn_red_normal.png", "image/ananke/ui/btn_red_pressed.png", b);
    set_btn_tex(child_node(form, "ananke_save_btn_reload", b), "image/ananke/ui/btn_red_normal.png", "image/ananke/ui/btn_red_pressed.png", b);
    set_btn_tex(child_node(form, "ananke_save_btn_done", b), "image/ananke/ui/btn_blue_normal.png", "image/ananke/ui/btn_blue_pressed.png", b);
}

static void save_close(P k, P e, P scene) {
    (void)k; (void)e;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    if (!scene || clean_ptr(scene) != s->scene) return;
    s->open = 0;
    s->waiting_saf = 0;
    s->can_reload = 0;
    refresh_save_modal(s, b);
}

static void save_open(P k, P e, P scene) {
    (void)e;
    P b = ui_base50();
    P kernel = k ? k : rd_ptr(scene, 8);
    P form = rd_ptr(scene, 0x60);
    if (!scene || !form || !is_form_main(form)) return;
    AnankeSaveUiState *s = save_state(b);
    s->scene = clean_ptr(scene);
    s->kernel = clean_ptr(kernel);
    s->form = clean_ptr(form);
    ensure_modal_created(form, b);
    s->open = 1;
    s->view = ANANKE_SAVE_VIEW_MAIN;
    s->waiting_saf = 0;
    s->can_reload = 0;
    jni_call_string(b, "readSummary", s->body_text, sizeof(s->body_text));
    if (!s->body_text[0]) copy_str(s->body_text, sizeof(s->body_text), "时间：尚未读取\n战役进度：就绪\n资源：—\n已拥有将领：点击下方操作管理档案");
    refresh_save_modal(s, b);
}

static void save_export(P k, P e, P scene) {
    (void)k; (void)e;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    if (!s->open || clean_ptr(scene) != s->scene) return;
    if (jni_call_void(b, "startExport")) {
        s->waiting_saf = 1;
    } else {
        s->view = ANANKE_SAVE_VIEW_RESULT;
        s->can_reload = 0;
        copy_str(s->body_text, sizeof(s->body_text), "未能调起系统文件选择器，请确认系统存储服务可用。");
        s->hint_text[0] = 0;
        refresh_save_modal(s, b);
    }
}

static void save_prompt_import(P k, P e, P scene) {
    (void)k; (void)e;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    if (!s->open || clean_ptr(scene) != s->scene) return;
    s->view = ANANKE_SAVE_VIEW_BACKUP;
    s->can_reload = 0;
    refresh_save_modal(s, b);
}

static void save_back_main(P k, P e, P scene) {
    (void)k; (void)e;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    if (!s->open || clean_ptr(scene) != s->scene) return;
    s->view = ANANKE_SAVE_VIEW_MAIN;
    s->waiting_saf = 0;
    s->can_reload = 0;
    jni_call_string(b, "readSummary", s->body_text, sizeof(s->body_text));
    refresh_save_modal(s, b);
}

static void save_backup_and_go(P k, P e, P scene) {
    (void)k; (void)e;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    if (!s->open || clean_ptr(scene) != s->scene) return;
    if (jni_call_void(b, "startBackupThenImport")) s->waiting_saf = 1;
}

static void save_skip_and_go(P k, P e, P scene) {
    (void)k; (void)e;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    if (!s->open || clean_ptr(scene) != s->scene) return;
    if (jni_call_void(b, "startDirectImport")) s->waiting_saf = 1;
}

static void save_reload_game(P k, P e, P scene) {
    (void)k; (void)e;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    if (!s->open || clean_ptr(scene) != s->scene) return;
    jni_call_void(b, "requestRestart");
}

void ananke_save_register(P scene) {
    if (!scene) return;
    P b = ui_base50();
    AnankeSaveUiState *s = save_state(b);
    s->scene = clean_ptr(scene);
    s->kernel = clean_ptr(rd_ptr(scene, 8));
    s->open = 0;
    s->waiting_saf = 0;

    bind_replace(scene, "btn_save_local", save_open, b);
    bind_replace(scene, "ananke_save_backdrop", save_close, b);
    bind_replace(scene, "ananke_save_win_block", save_noop, b);
    bind_replace(scene, "ananke_save_close", save_close, b);
    bind_replace(scene, "ananke_save_btn_export", save_export, b);
    bind_replace(scene, "ananke_save_btn_import", save_prompt_import, b);
    bind_replace(scene, "ananke_save_btn_back", save_back_main, b);
    bind_replace(scene, "ananke_save_btn_done", save_back_main, b);
    bind_replace(scene, "ananke_save_btn_backup_go", save_backup_and_go, b);
    bind_replace(scene, "ananke_save_btn_skip_go", save_skip_and_go, b);
    bind_replace(scene, "ananke_save_btn_reload", save_reload_game, b);
}

void ananke_save_layout(P form, float view_width, float view_height, P base) {
    if (!is_form_main(form)) return;
    AnankeSaveUiState *s = save_state(base);
    if (s->form != clean_ptr(form)) {
        s->form = clean_ptr(form);
    }
    ensure_modal_created(form, base);
    layout_save_modal(s, form, view_width, view_height, base);
}

static int starts_with(const char *s, const char *p, const char **rest) {
    while (*p && *s == *p) { s++; p++; }
    if (*p) return 0;
    if (rest) *rest = s;
    return 1;
}

void ananke_save_tick(P kernel, P b) {
    AnankeSaveUiState *s = save_state(b);
    if (!s->open || !s->waiting_saf || !s->scene || !s->form) return;
    if (clean_ptr(rd_ptr(s->scene, 0x60)) != s->form) {
        s->open = 0;
        s->waiting_saf = 0;
        return;
    }
    char status[1100];
    jni_call_string(b, "pollStatus", status, sizeof(status));
    if (!status[0]) return;
    s->waiting_saf = 0;
    s->kernel = clean_ptr(kernel);
    s->view = ANANKE_SAVE_VIEW_RESULT;

    const char *payload = status;
    if (starts_with(status, "OK_IMPORT|", &payload)) {
        s->can_reload = 1;
        copy_str(s->body_text, sizeof(s->body_text), payload);
        copy_str(s->hint_text, sizeof(s->hint_text), "已通过校验并完成原子切换。点击「立即重载」刷新生效。");
    } else if (starts_with(status, "OK_EXPORT|", &payload)) {
        s->can_reload = 0;
        copy_str(s->body_text, sizeof(s->body_text), payload);
        copy_str(s->hint_text, sizeof(s->hint_text), "提取成功，请妥善保存导出文件。");
    } else if (starts_with(status, "CANCEL|", &payload)) {
        s->can_reload = 0;
        copy_str(s->body_text, sizeof(s->body_text), payload);
        copy_str(s->hint_text, sizeof(s->hint_text), "操作已取消。");
    } else if (starts_with(status, "ERR|", &payload)) {
        s->can_reload = 0;
        copy_str(s->body_text, sizeof(s->body_text), payload);
        copy_str(s->hint_text, sizeof(s->hint_text), "校验失败时原存档已自动恢复，请放心使用。");
    } else {
        s->can_reload = 0;
        copy_str(s->body_text, sizeof(s->body_text), status);
        s->hint_text[0] = 0;
    }
    refresh_save_modal(s, b);
}
