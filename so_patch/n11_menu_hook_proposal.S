/*
 * so_patch/n11_menu_hook_proposal.S
 * AG09 N1.1 / 工单 08 N1.7 / 工单 05 N11.4: Main Menu Video Hook Proposal
 * (DESIGN & UNICORN TEST ONLY — NOT APPLIED TO ANY DELIVERED .SO)
 *
 * Target binary: Purgatory 12.9 libeuropean-war-6w.so (MD5 4e44472909398fe43dc3e78858adcd5a)
 * Code cave segment: LOAD[vaddr 0x01e5c000..0x01e6c000, file_off 0x018e8000..0x018f8000, RX]
 *   Code cave base : vaddr 0x01e61000 (file_off 0x018ed000)
 * State page segment: LOAD[vaddr 0x01e6c000..0x01e70000, file_off 0x018f8000..0x018fc000, RW]
 *   State base     : vaddr 0x01e6f000 (file_off 0x018fb000)
 *     +0x00 int32  init_state          (0=uninit, 1=ready, -1=fallback)
 *     +0x04 int32  is_main_menu        (0=no, 1=pure form_main)
 *     +0x08 uint64 pfn_glBlendFuncSep  (resolved via dlsym / dlopen("libGLESv2.so"))
 *     +0x10 int32  last_notified_init  (0=never notified, 1=initialized)
 *     +0x14 int32  last_active
 *     +0x18 int32  last_battle_mode
 *     +0x1c int32  last_battle_ident
 *
 * Displaced Hook Site 1:
 *   vaddr 0x001dd3ec | file_off 0x001dd3ec | raw_le 00013fd6 | blr x8   -->  bl cave_hook1_beginframe
 * Displaced Hook Site 2:
 *   vaddr 0x0016e2e4 | file_off 0x0016e2e4 | raw_le f5b87414 | b #0x1e9c6b8 --> b cave_hook2_applyblend
 */

    .text
    .global cave_hook1_beginframe
    .global cave_hook2_applyblend
    .global cave_rodata_start
    .global cave_rodata_end

/* ============================================================================
 * Hook 1: Replaces `blr x8` at vaddr 0x001dd3ec inside CGameApp::Render
 * Entry state at 0x001dd3ec:
 *   x0  = ecGraphicsGL* (0x00905fc0)
 *   x8  = vtable[+0x28] = ecGraphicsGL::BeginFrame (0x0016e070)
 *   x19 = CGameApp*
 *   x30 = 0x001dd3f0 (return address from `bl cave_hook1_beginframe`)
 * ============================================================================ */
cave_hook1_beginframe:
    sub     sp, sp, #0x70
    stp     x29, x30, [sp, #0x00]
    stp     x19, x20, [sp, #0x10]
    stp     x21, x22, [sp, #0x20]
    stp     x23, x24, [sp, #0x30]
    stp     d8,  d9,  [sp, #0x40]

    /* 1. Execute original displaced instruction: blr x8 (ecGraphicsGL::BeginFrame) */
    blr     x8

    /* 2. Real stock .so detection chain for pure CSceneMain (form_main visible & no fullscreen child panel) */
    mov     w20, wzr                    /* w20 = is_main_menu = 0 */
    cbz     x19, .Lstore_menu_state
    ldr     x0, [x19, #0x180]           /* x0 = [CGameApp + 0x180] = CSceneManager* (0x001dd44c) */
    cbz     x0, .Lstore_menu_state
    ldr     x8, [x0, #0x78]             /* +0x78 m_pTransitionScene (0x001eaf88, cleared at 0x001eafec; +0x80 is permanent SceneLoading cache from 0x001eadbc) */
    cbnz    x8, .Lstore_menu_state
    bl      fn_CSceneMgr_GetActiveScene /* 0x001ebd14 -> checks +0x60..0x68 queue then +0x28..0x38 list */
    cbz     x0, .Lstore_menu_state
    mov     x21, x0                     /* x21 = active top CScene* */

    ldr     x8, [x21, #0x00]            /* [top + 0x00] = vptr */
    adrp    x9, sym_vtable_CSceneMain   /* 0x008c2cc8 (set in CSceneMain::CSceneMain at 0x00251f98..0x00251fa0) */
    add     x9, x9, :lo12:sym_vtable_CSceneMain
    cmp     x8, x9
    b.ne    .Lstore_menu_state

    ldr     x22, [x21, #0x60]           /* x22 = [CScene + 0x60] = form_main CControl* (set at 0x001e69e4) */
    cbz     x22, .Lstore_menu_state
    ldr     w8, [x22, #0x54]            /* [CControl + 0x54] = int32 m_bVisible (set in SetVisible 0x002e5c24) */
    cbz     w8, .Lstore_menu_state

    /* Check child "lg_panel" (0x016edba2) is absent or invisible ([ctrl + 0x54] == 0) */
    mov     x0, x22
    adrp    x1, str_lg_panel
    add     x1, x1, :lo12:str_lg_panel
    bl      fn_CControl_GetChildByName  /* 0x002e51c4 -> 0x07280c94 -> 0x07c73220 -> 0x01f42000 */
    cbz     x0, .Lcheck_lc_cover
    ldr     w8, [x0, #0x54]
    cbnz    w8, .Lstore_menu_state

.Lcheck_lc_cover:
    /* Check child "lc_cover_panel" (0x07f71c3a) is absent or invisible ([ctrl + 0x54] == 0) */
    mov     x0, x22
    adrp    x1, str_lc_cover_panel
    add     x1, x1, :lo12:str_lc_cover_panel
    bl      fn_CControl_GetChildByName  /* 0x002e51c4 */
    cbz     x0, .Lmenu_confirmed
    ldr     w8, [x0, #0x54]
    cbnz    w8, .Lstore_menu_state

.Lmenu_confirmed:
    mov     w20, #1

    /* Re-clear color buffer to transparent (0, 0, 0, 0) overriding BeginFrame's alpha=1.0 clear */
    fmov    s0, wzr
    fmov    s1, wzr
    fmov    s2, wzr
    fmov    s3, wzr
    bl      plt_glClearColor            /* 0x00160400 (GOT 0x008f0668) */
    mov     w0, #0x4000                 /* GL_COLOR_BUFFER_BIT */
    bl      plt_glClear                 /* 0x00156960 */

.Lstore_menu_state:
    adrp    x23, rw_state_01e6f000
    str     w20, [x23, #0x04]           /* state.is_main_menu = w20 */

    /* Read BattleMode ("BattleMode" 0x017a1b24) & BattleIdent ("BattleIdent" 0x017a1ac6) via 0x001ddc9c -> 0x00369684 */
    mov     w21, wzr
    mov     w22, wzr
    cbz     x19, .Lcheck_notify
    mov     x0, x19
    adrp    x1, str_BattleMode
    add     x1, x1, :lo12:str_BattleMode
    bl      fn_CGameApp_GetIntVar       /* 0x001ddc9c -> b #0x369684 */
    mov     w21, w0

    mov     x0, x19
    adrp    x1, str_BattleIdent
    add     x1, x1, :lo12:str_BattleIdent
    bl      fn_CGameApp_GetIntVar       /* 0x001ddc9c -> b #0x369684 */
    mov     w22, w0

.Lcheck_notify:
    ldr     w8, [x23, #0x10]            /* last_notified_init */
    cbz     w8, .Ldo_notify
    ldr     w9, [x23, #0x14]            /* last_active */
    cmp     w9, w20
    b.ne    .Ldo_notify
    cbz     w20, .Lhook1_done           /* off-menu steady state: skip mode/ident comparison */
    ldr     w9, [x23, #0x18]
    cmp     w9, w21
    b.ne    .Ldo_notify
    ldr     w9, [x23, #0x1c]
    cmp     w9, w22
    b.eq    .Lhook1_done

.Ldo_notify:
    mov     w8, #1
    str     w8,  [x23, #0x10]
    str     w20, [x23, #0x14]
    str     w21, [x23, #0x18]
    str     w22, [x23, #0x1c]

    /* JniMethodInfo jmi at [sp + 0x50] (24 bytes: {JNIEnv* env, jclass cls, jmethodID mid}) */
    add     x0, sp, #0x50
    adr     x1, .Lstr_jni_cls
    adr     x2, .Lstr_jni_mtd
    adr     x3, .Lstr_jni_sig
    bl      fn_Jni_getStaticMethodInfo  /* 0x00300a00 */
    cbz     w0, .Lhook1_done

    ldp     x0, x1, [sp, #0x50]         /* x0 = JNIEnv*, x1 = jclass */
    ldr     x2, [sp, #0x60]             /* x2 = jmethodID */
    mov     w3, w20                     /* arg1: active (0/1) */
    mov     w4, w21                     /* arg2: battleMode */
    mov     w5, w22                     /* arg3: battleIdent */
    bl      fn_Jni_CallStaticVoid       /* 0x002ca93c (vtable +0x470 CallStaticVoidMethodV) */

    /* DeleteLocalRef(env, jclass) via (*env)->DeleteLocalRef ([vtable + 0xb8]) */
    ldp     x0, x1, [sp, #0x50]
    ldr     x8, [x0]
    ldr     x8, [x8, #0xb8]
    blr     x8

.Lhook1_done:
    ldp     d8,  d9,  [sp, #0x40]
    ldp     x23, x24, [sp, #0x30]
    ldp     x21, x22, [sp, #0x20]
    ldp     x19, x20, [sp, #0x10]
    ldp     x29, x30, [sp, #0x00]
    add     sp, sp, #0x70
    ret

/* ============================================================================
 * Hook 2: Replaces `b #0x1e9c6b8` at vaddr 0x0016e2e4 (ecGraphicsGL::ApplyBlendMode)
 * Entry state at 0x0016e2e4:
 *   x0 = ecGraphicsGL* this
 *   w1 = int blend_mode (1 = additive glow, 2 = standard straight alpha, 3..8 = others)
 *   x30 = caller return address (from ecGraphicsGL::Flush 0x0016e870 `blr x8`)
 * ============================================================================ */
cave_hook2_applyblend:
    adrp    x8, rw_state_01e6f000
    ldr     w9, [x8, #0x04]             /* is_main_menu */
    cbz     w9, .Lfallback_stock
    cmp     w1, #1
    b.eq    .Lhandle_sep
    cmp     w1, #2
    b.ne    .Lfallback_stock

.Lhandle_sep:
    ldr     w10, [x8, #0x00]            /* init_state: 0=uninit, 1=ready, -1=failed */
    tbnz    w10, #31, .Lfallback_stock  /* init_state < 0 -> stock glBlendFunc fallback */
    cbnz    w10, .Lhave_pfn

    /* Lazy one-time resolution of glBlendFuncSeparate via dlsym / dlopen("libGLESv2.so") */
    sub     sp, sp, #0x30
    stp     x29, x30, [sp, #0x00]
    stp     x19, x20, [sp, #0x10]
    stp     x0,  x1,  [sp, #0x20]
    mov     x19, x8

    mov     x0, xzr                     /* RTLD_DEFAULT == 0 on Android LP64 Bionic */
    adr     x1, .Lstr_glBlendFuncSep
    bl      plt_dlsym                   /* 0x00164000 (GOT 0x008f2468) */
    cbnz    x0, .Lresolved_ok

    adrp    x0, str_libGLESv2           /* "libGLESv2.so" in .dynstr at 0x00047e6b */
    add     x0, x0, :lo12:str_libGLESv2
    mov     w1, #2                      /* RTLD_NOW */
    bl      plt_dlopen                  /* 0x001629b0 (GOT 0x008f1940) */
    cbz     x0, .Lresolved_fail
    adr     x1, .Lstr_glBlendFuncSep
    bl      plt_dlsym
    cbz     x0, .Lresolved_fail

.Lresolved_ok:
    str     x0, [x19, #0x08]
    mov     w9, #1
    str     w9, [x19, #0x00]
    mov     x8, x19
    ldp     x0,  x1,  [sp, #0x20]
    ldp     x19, x20, [sp, #0x10]
    ldp     x29, x30, [sp, #0x00]
    add     sp, sp, #0x30
    b       .Lhave_pfn

.Lresolved_fail:
    mov     w9, #-1
    str     w9, [x19, #0x00]
    ldp     x0,  x1,  [sp, #0x20]
    ldp     x19, x20, [sp, #0x10]
    ldp     x29, x30, [sp, #0x00]
    add     sp, sp, #0x30
    b       .Lfallback_stock

.Lhave_pfn:
    ldr     x16, [x8, #0x08]            /* pfn_glBlendFuncSeparate */
    cbz     x16, .Lfallback_stock
    cmp     w1, #2
    b.eq    .Lmode2_alpha

    /* mode == 1 (additive glow anim_mainui): glBlendFuncSeparate(0x0302, 1, 0, 1) */
    mov     w0, #0x0302                 /* GL_SRC_ALPHA */
    mov     w1, #1                      /* GL_ONE */
    mov     w2, wzr                     /* GL_ZERO */
    mov     w3, #1                      /* GL_ONE */
    br      x16                         /* tail-call returns directly to Flush caller */

.Lmode2_alpha:
    /* mode == 2 (standard straight-alpha UI): glBlendFuncSeparate(0x0302, 0x0303, 1, 0x0303) */
    mov     w0, #0x0302                 /* GL_SRC_ALPHA */
    mov     w1, #0x0303                 /* GL_ONE_MINUS_SRC_ALPHA */
    mov     w2, #1                      /* GL_ONE */
    mov     w3, #0x0303                 /* GL_ONE_MINUS_SRC_ALPHA */
    br      x16                         /* tail-call returns directly to Flush caller */

.Lfallback_stock:
    b       orig_applyblend_01e9c6b8

/* Inline read-only C-strings inside the code cave (padded to 4-byte boundary) */
cave_rodata_start:
.Lstr_glBlendFuncSep:
    .asciz  "glBlendFuncSeparate"
.Lstr_jni_cls:
    .asciz  "com/easytech/lib/ecNative"
.Lstr_jni_mtd:
    .asciz  "onMainMenuVideoState"
.Lstr_jni_sig:
    .asciz  "(III)V"
    .balign 4
cave_rodata_end:
