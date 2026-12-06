ENTRY(recruit_entry10)
SECTIONS {
 /* The stock pages at 0x67c0000 and 0x6800000 delimit this separate region. */
 .combined_text2930 0x67c4000 : {
   *lto.o(.textpresentation2928)
   *realism_visibility_ui2918.o(.text2913)
   *realism_orders2918.o(.text2913)
 }
 .combined_read2930 : ALIGN(16) {
   *(.rodata.plate_alias110)
   *forms165-frame-pointer.o(.rodata147)
 }
 ASSERT(ADDR(.combined_text2930) == 0x67c4000 && SIZEOF(.combined_text2930) > 0, "combined code placement")
 ASSERT(SIZEOF(.combined_read2930) > 0 && . <= 0x6800000, "combined region reaches the next stock page")
 /* Independent non-LTO objects preserve their exact reviewed source bytes. */
 .repair_text2936 0x68c4000 : {
   *diplomacy124-placed.o(.text .text.* .text147 .text2913 .textpresentation2928)
   *equipment-growth2937-placed.o(.text .text.* .text147)
   *equipment-growth2937-assembly.o(.text .text.* .text147)
   *equipment-instances2937-placed.o(.text .text.* .text147)
   *victory2936-placed.o(.text .text.* .text147)
   *overview2936-placed.o(.text .text.* .text147)
 }
 .repair_read2936 : ALIGN(16) {
   *diplomacy124-placed.o(.rodata .rodata.* .rodata147 .rodata2913 .ropresentation2928)
   *equipment-growth2937-placed.o(.rodata .rodata.* .rodata147)
   *equipment-growth2937-assembly.o(.rodata .rodata.* .rodata147)
   *equipment-instances2937-placed.o(.rodata .rodata.* .rodata147)
   *victory2936-placed.o(.rodata .rodata.* .rodata147)
   *overview2936-placed.o(.rodata .rodata.* .rodata147)
 }
 ASSERT(ADDR(.repair_text2936) == 0x68c4000 && SIZEOF(.repair_text2936) > 0, "separate repair placement")
 ASSERT(. <= 0x68f0000, "separate repair reaches upstream page")
 /* Three complete 16 KiB pages between the last stock page and our fixed PHDR table. */
 .presentation_text2928 0x65c4000 : { *(.textpresentation2928) }
 .presentation_read2928 : ALIGN(16) { *(.ropresentation2928) }
 ASSERT(. <= 0x65d0000, "presentation code exceeds the pre-PHDR space")
 . = 0x65d4000;
 .text : { *(.text) *(.text.*) }
 .rodata : { *(.rodata) *(.rodata.*) }
 .data : { *(.data) *(.data.*) *(.got) *(.got.*) }
 /* After the last stock 16 KiB page, before the fixed R147 extension. */
 .catalogue_text2928 0x6704000 : { *(.text2928) }
 .catalogue_read2928 : ALIGN(16) { *(.rodata2928) }
 ASSERT(. <= 0x6710000, "encyclopedia exceeds three reserved 16 KiB pages")
 .extra147 0x6710000 : { *(.text147) *(.rodata147) }
 .extra2913 0x6804000 : { *(.text2913) *(.rodata2913) }
 /* The pinned upstream has PT_LOAD pages at each of these addresses. */
 ASSERT(. <= 0x68c0000, "faction code/data exceeds upstream page at 0x68c0000")
 ASSERT(ADDR(.extra147) + SIZEOF(.extra147) <= 0x67c0000, "extension code/data exceeds upstream page at 0x67c0000")
 ASSERT(ADDR(.data) + SIZEOF(.data) <= 0x6700000, "primary code/data exceeds upstream page at 0x6700000")
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}

/* Direct resumes after the checked action-reset instructions. */
actions_continue_movement_refill92 = 0x1f62e4;
actions_continue_movement_set92 = 0x1f8598;
actions_continue_movement_conditional92 = 0x1f85e0;
actions_continue_movement_percent92 = 0x1f861c;
actions_continue_turn_movement92 = 0x1f8678;
actions_continue_turn_flags92 = 0x1f8688;
actions_continue_area_active92 = 0x1f24e4;
actions_continue_status_active92 = 0x225cbc;
actions_continue_move_active92 = 0x63000c0;
actions_continue_battle_reactivate92 = 0x810062c;
actions_continue_owner_active92 = 0x1f1d9c;
actions_continue_quota_active92 = 0x568018c;
actions_continue_owner_flags92 = 0x1f1f58;
entities_script_birth_continue92 = 0x233314;

active_scene_continue92 = 0x26e520;
history_continue_place92 = 0x1f10e4;
history_continue_recruit_place92 = 0x1f126c;
history_continue_move92 = 0x1f15dc;
history_continue_batch_relocate92 = 0x18493b4;
history_continue_relocate92 = 0x184f11c;
history_continue_swap_first92 = 0x1ddf258;
history_continue_swap_second92 = 0x1ddf25c;
harbor_diplomacy_turn_continue136 = 0x2031474;
harbor_diplomacy_apply_continue136 = 0x203a7d0;
harbor_diplomacy_rebuild_continue136 = 0x203bfc8;
harbor_diplomacy_sync_continue136 = 0x20148fc;
harbor_diplomacy_extend_continue136 = 0x203d880;
harbor_army_init_continue136 = 0x1f4c64;

country_resume106 = 0x2beb50;
book_strings106 = 0x6f4000;
book_resume106 = 0x2c5408;
skill_initial_compare144 = 0x209aac;
skill_initial_next144 = 0x209ab4;
campaign_reward_compare144 = 0x1768c20;
campaign_view_stock144 = 0x718059c;
stage_catalog_continue173 = 0x2ad584;

stage_reward_query148 = 0x235348;
stage_random_original148 = 0x17a6e78;
stage_random_skip148 = 0x235afc;

diplomacy_compare_next2925 = 0x203d974;
diplomacy_roster_actor2925 = 0x203d91c;
diplomacy_roster_finished2925 = 0x203d9d8;
diplomacy_store_player2925 = 0x203c138;
diplomacy_recipient_error2925 = 0x2007590;
diplomacy_recipient_continue2925 = 0x2007610;

facility_move_continue2925 = 0x1f2d80;
facility_move_refuse2925 = 0x1f2dd8;
facility_button_show2925 = 0x1cea38;
facility_button_skip2925 = 0x1ce9c4;
facility_button_stock2925 = 0x1cea14;
facility_confirm_skip2925 = 0x26f370;
facility_confirm_continue2925 = 0x26f348;
facility_apply_skip2925 = 0x26e910;
facility_apply_continue2925 = 0x26e8cc;
facility_order_stock2925 = 0x201b68;
facility_order_return2925 = 0x201be0;

muster_manual_stock2925 = 0x20470b8;
muster_accept_stock2925 = 0x28e31c;
muster_accept_handled2925 = 0x28e3fc;

life_continue_owner_1f0b70 = 0x1f0b74;
life_continue_owner_1f1d78 = 0x1f1d7c;
life_continue_owner_1f1d8c = 0x1f1d90;
life_continue_owner_1f1dc8 = 0x1f1dcc;
life_continue_owner_1f1de4 = 0x1f1de8;
life_continue_owner_1f1e64 = 0x1f1e68;
life_continue_owner_1f1edc = 0x1f1ee0;
life_continue_owner_1f1f30 = 0x1f1f34;
life_continue_owner_1f2434 = 0x1f2438;
life_continue_owner_1f4590 = 0x1f4594;
life_continue_health_1f5044 = 0x1f5048;
life_continue_health_1f5050 = 0x1f5054;
life_continue_health_1f63e0 = 0x1f63e4;
life_continue_health_1f6450 = 0x1f6454;
life_continue_health_1f6524 = 0x1f6528;
life_continue_health_1f65e0 = 0x1f65e4;
life_continue_health_1f6674 = 0x1f6678;
life_continue_health_1f6700 = 0x1f6704;
life_continue_health_1f6784 = 0x1f6788;
life_continue_health_1f8974 = 0x1f8978;
life_continue_owner_1fe840 = 0x1fe844;
life_continue_health_1761294 = 0x1761298;
life_continue_health_1761514 = 0x1761518;
life_continue_health_17615bc = 0x17615c0;
life_continue_health_1762da8 = 0x1762dac;
life_continue_health_184bdbc = 0x184bdc0;
life_continue_health_184bfb4 = 0x184bfb8;
life_continue_health_5360ad4 = 0x5360ad8;
life_continue_health_538021c = 0x5380220;
life_continue_health_53a021c = 0x53a0220;
life_continue_health_53c021c = 0x53c0220;
life_continue_health_53e021c = 0x53e0220;
life_continue_health_540021c = 0x5400220;
life_continue_health_542021c = 0x5420220;
life_continue_health_620039c = 0x62003a0;
life_continue_health_6f03d40 = 0x6f03d44;

area_continue_owner_1f0b60 = 0x1f0b64;
area_continue_owner_1f1468 = 0x1f146c;
area_continue_owner_1f14e4 = 0x1f14e8;
area_continue_owner_1f1d68 = 0x1f1d6c;
area_continue_owner_1f1db8 = 0x1f1dbc;
area_continue_owner_1f1e48 = 0x1f1e4c;
area_continue_owner_1f1ed0 = 0x1f1ed4;
area_continue_owner_1f22c8 = 0x1f22cc;
area_continue_owner_1f2424 = 0x1f2428;
area_continue_owner_1f4580 = 0x1f4584;

raven_unlock_stock105 = 0x17a2158;
raven_unlock_continue105 = 0x17a20bc;
raven_unlock_denied143 = 0x17a2170;
raven_file_manager109 = 0x16d2bc;
raven_story_drain_continue137 = 0x1c5d60;
raven_story_turn_continue137 = 0x1c5500;
raven_routes_condition_continue139 = 0x1b4a94;

/* 需求H：晋升钩子的两个返回点（原版 FUN_002258c8 case 0x6c）。 */
policy_continue_promotion195 = 0x225b28;
policy_skip_promotion195 = 0x225d18;

ai2918_plan_original = 0x23b350;
ai2918_attack_continue = 0x23e584;
ai2918_move_continue = 0x23c83c;
ai2918_garrison_continue = 0x1f1070;
ai2918_targets_continue = 0x7b8000c;

rv_ui_draw_continue2918 = 0x1f5170;
rv_ui_effect_continue2918 = 0x1f55ec;
rv_ui_garrison_continue2918 = 0x1f545c;
rv_ui_city_continue2918 = 0x1fc2cc;
rv_ui_moving_continue2918 = 0x1d05ec;
rv_ui_moving_skip2918 = 0x1d0674;
rv_ui_panel_continue2918 = 0x1ce7ac;
/* Preserve the entire existing author wrapper, never bypass it. */
rv_ui_click_original2918 = 0x7c50360;

/* Preserve every upstream author wrapper, including 0x8016b6c. */
realism_orders_stock2918 = 0x7c625e0;

conquest_population_continue2925 = 0x20071c;
tech_reset_click_continue2925 = 0x28e5c0;
overview_authored_bounds2925 = 0x20a0054;
overview_frame_continue2925 = 0x2000f08;
