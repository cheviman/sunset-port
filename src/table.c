/**
 *    Name:        table.c
 *    Description: the code the board runs by address (the vectors' handlers), the reset entry, and the tables the game loads by name
 *    Version:     0.1.0
 *    Created:     29-11-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    Sunset Riders (arcade, Konami 1991): the game's 68000 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

/* what the code carries in its registers (game.h) */
uint32_t memory_sp = 0x104E00u, test_page_high_word = 0u, nearby_player = 0u, script_arguments = 0u, stage_script_place = 0u, tile_ram_cursor = 0u, probe_x_0_7 = 0u, probe_x_8_15 = 0u, probe_x_16_31 = 0u, probe_y_0_15 = 0u, probe_y_16_31 = 0u, second_probe_x_0_15 = 0u, second_probe_x_16_31 = 0u, probe_tile_number_0_7 = 0u, probe_tile_number_8_15 = 0u, probe_tile_number_16_31 = 0u, probe_tile_kind_0_15 = 0u, probe_tile_kind_16_31 = 0u, ground_distance_0_7 = 0u, ground_distance_8_31 = 0u, fetch_x_offset_0_7 = 0u, fetch_x_offset_8_15 = 0u, fetch_x_offset_16_31 = 0u;

/* the same, for the runtime to put back what an interrupt's handler found there when it returns, as the
   handler does */
uint32_t *const game_context[] = { &memory_sp, &test_page_high_word, &nearby_player, &script_arguments, &stage_script_place, &tile_ram_cursor, &probe_x_0_7, &probe_x_8_15, &probe_x_16_31, &probe_y_0_15, &probe_y_16_31, &second_probe_x_0_15, &second_probe_x_16_31, &probe_tile_number_0_7, &probe_tile_number_8_15, &probe_tile_number_16_31, &probe_tile_kind_0_15, &probe_tile_kind_16_31, &ground_distance_0_7, &ground_distance_8_31, &fetch_x_offset_0_7, &fetch_x_offset_8_15, &fetch_x_offset_16_31 };
const size_t game_context_count = 23;

/* How call_code() runs reset_and_run_hardware_test from a slot that holds its address: with 0 for what
   it takes, and what it hands back dropped. */
static void call_001EA4(void)
{
	uint32_t out_d0 = 0, buffer = 0;
	reset_and_run_hardware_test(&out_d0, &buffer);
}

/* How call_code() runs reset_and_run_game_init from a slot that holds its address: with 0 for what it
   takes, and what it hands back dropped. */
static void call_001EBC(void)
{
	uint32_t out_d0 = 0, buffer = 0;
	reset_and_run_game_init(&out_d0, &buffer);
}

/* the handlers of the vectors (the reset, the exceptions, the interrupts), by address */
const game_code_entry game_code[] =
{
	{ 0x001000u, init_video_and_palette },
	{ 0x001E90u, set_interrupt_mask_six },
	{ 0x001E9Au, set_interrupt_mask_zero },
	{ 0x001EA4u, call_001EA4 },
	{ 0x001EBCu, call_001EBC },
	{ 0x001ED4u, halt_forever },
	{ 0x001EF2u, handle_frame_interrupt },
};

const size_t game_code_count = 7;

/* the code at the reset vector */
void game_entry(void)
{
	init_video_and_palette();
}

const void *code_table_00158e_data;
const void *eeprom_signature_entries_data;
const void *eeprom_signature_bytes_data;
const void *star_scale_x_steps_data;
const void *star_scale_y_steps_data;
const void *demos_data;
const void *demo_inputs_data;
const void *demo_input_stream_pointers_data;
const void *player_credits_addresses_data;
const void *code_table_004844_data;
const void *data_0049e8_data;
const void *area_bytes_004cf4_data;
const void *sprite_list_table_004cfc_data;
const void *data_0054e4_data;
const void *tally_player_texts_data;
const void *data_00552c_data;
const void *tally_name_texts_data;
const void *tally_reward_texts_data;
const void *bounty_stage_reward_codes_data;
const void *bonus_hits_1up_text_data;
const void *bonus_hits_p1_text_priority_data;
const void *bonus_hits_2up_text_data;
const void *bonus_hits_p2_text_priority_data;
const void *bonus_hits_3up_text_data;
const void *bonus_hits_p3_text_priority_data;
const void *bonus_hits_4up_text_data;
const void *bonus_hits_p4_text_priority_data;
const void *appear_position_tables_data;
const void *data_0077ce_data;
const void *bonus_hit_counters_data;
const void *object_by_status_data;
const void *data_0078e6_data;
const void *data_0078ec_data;
const void *transition_object_y_by_angle_data;
const void *transition_position_tables_data;
const void *data_007b42_data;
const void *data_007b46_data;
const void *data_007b4e_data;
const void *data_007b56_data;
const void *data_007b5e_data;
const void *data_007b64_data;
const void *data_007b74_data;
const void *horse_rider_start_y_by_angle_data;
const void *data_007bd4_data;
const void *boss_score_places_data;
const void *code_table_0087a6_data;
const void *rom_test_texts_7_data;
const void *first_extend_line_tile_position_data;
const void *font_table_0090e4_data;
const void *text_colour_pairs_data;
const void *char_group_background_fill_bytes_data;
const void *continue_panel_tile_addresses_data;
const void *big_digit_tile_codes_data;
const void *game_texts_data;
const void *data_009b8e_data;
const void *rom_test_texts_data;
const void *rom_test_texts_0_data;
const void *stage_texts_data;
const void *stage_texts_2_data;
const void *stage_header_text_attribute_data;
const void *stage_texts_33_data;
const void *data_00a768_data;
const void *data_00a76c_data;
const void *data_00a770_data;
const void *data_00a774_data;
const void *ranking_texts_data;
const void *data_00a7dc_data;
const void *data_00a7e0_data;
const void *data_00a7e4_data;
const void *data_00a7e8_data;
const void *data_00aa52_data;
const void *data_00aa68_data;
const void *data_00aa6c_data;
const void *data_00aa70_data;
const void *data_00aa74_data;
const void *data_00aa78_data;
const void *data_00aa7c_data;
const void *default_best_high_score_data;
const void *high_score_texts_data;
const void *data_00b8b2_data;
const void *data_00b8b6_data;
const void *data_00b8ba_data;
const void *data_00b8be_data;
const void *data_00b8c2_data;
const void *data_00b8c6_data;
const void *data_00c2b8_data;
const void *data_00c2bc_data;
const void *data_00c2c0_data;
const void *data_00c2c4_data;
const void *data_00c2c8_data;
const void *data_00c2cc_data;
const void *data_00c2d0_data;
const void *data_00c2d4_data;
const void *data_00c2d8_data;
const void *data_00c2dc_data;
const void *data_00c2e0_data;
const void *data_00c6c4_data;
const void *data_00ca54_data;
const void *palette_banks_00ce52_data;
const void *palette_step_bits_00d000_data;
const void *palette_step_bits_00d046_data;
const void *palette_table_00d16a_data;
const void *palette_table_00d18a_data;
const void *palette_table_00d3c2_data;
const void *palette_table_00d8e2_data;
const void *rank_bases_data;
const void *rank_steps_data;
const void *area_bytes_012fbc_data;
const void *scale_table_data;
const void *code_table_013956_data;
const void *object_slot_run_starts_data;
const void *object_slot_run_ends_data;
const void *damage_player_by_hit_mask_data;
const void *player_object_addresses_data;
const void *angle_table_data;
const void *object_part_counts_data;
const void *wave_scripts_data;
const void *code_table_0179ca_data;
const void *code_table_0179e8_data;
const void *code_table_017aea_data;
const void *code_table_017b24_data;
const void *code_table_017c8c_data;
const void *data_017ed0_data;
const void *test_mode_item_handlers_data;
const void *data_0180b4_data;
const void *first_extend_score_by_setting_data;
const void *data_01814c_data;
const void *fourth_option_extra_values_data;
const void *code_table_01821c_data;
const void *code_table_018686_data;
const void *data_01879e_data;
const void *code_table_018a58_data;
const void *code_table_018aa6_data;
const void *code_table_018ae2_data;
const void *data_018c50_data;
const void *code_table_018e5a_data;
const void *code_table_018f50_data;
const void *code_table_019384_data;
const void *code_table_019394_data;
const void *code_table_0193a4_data;
const void *code_table_0193b4_data;
const void *data_019ad0_data;
const void *eeprom_image_checksum_last_byte_data;
const void *data_019ad2_data;
const void *bit_masks_01e57a_data;
const void *player_slot_addresses_data;
const void *data_0203a2_data;
const void *code_table_020f52_data;
const void *data_0210a0_data;
const void *code_table_021a86_data;
const void *code_table_0222be_data;
const void *data_0225a0_data;
const void *target_search_window_offsets_data;
const void *data_02269e_data;
const void *data_02279a_data;
const void *enemy_walk_fall_probe_offsets_data;
const void *dynamite_hit_countdown_tables_data;
const void *data_022a62_data;
const void *boss_wave_probe_offsets_data;
const void *code_table_023080_data;
const void *enemy_aim_pattern_tables_data;
const void *data_0232a2_data;
const void *data_0232de_data;
const void *code_table_023352_data;
const void *data_0234ee_data;
const void *scale_steps_0238d2_data;
const void *data_0246c8_data;
const void *random_x_band_ends_data;
const void *data_02711c_data;
const void *code_table_0276a6_data;
const void *code_table_02794c_data;
const void *code_table_02879c_data;
const void *data_02895e_data;
const void *code_table_0292ba_data;
const void *spawned_object_default_flags_data;
const void *spawned_object_rest_y_data;
const void *code_table_029b1c_data;
const void *scale_step_table_04133c_data;
const void *scenery_zoom_wobble_indexes_data;
const void *code_table_0416ba_data;
const void *data_04175e_data;
const void *data_04246c_data;
const void *data_0424b6_data;
const void *child_script_table_0428a8_data;
const void *start_values_044a2e_data;
const void *object_start_rest_y_data;
const void *object_start_attack_data;
const void *data_044af6_data;
const void *table_setup_object_rest_y_data;
const void *table_setup_object_attack_data;
const void *data_044d3a_data;
const void *projectile_rest_y_data;
const void *projectile_attack_data;
const void *box_0459d6_data;
const void *rider_physics_probe_offsets_data;
const void *code_table_0459de_data;
const void *data_047e52_data;
const void *enemy_spawn_y_offset_data;
const void *rider_mount_point_offsets_data;
const void *rider_mount_y_by_facing_data;
const void *data_0483d4_data;
const void *bit_masks_0489b2_data;
const void *box_04912e_data;
const void *rider_collision_probe_offsets_data;
const void *code_table_049136_data;
const void *data_04ac88_data;
const void *data_04afbe_data;
const void *enemy_action_probe_offsets_data;
const void *code_table_04afc6_data;
const void *data_04b612_data;
const void *data_04b8c0_data;
const void *rider_state_probe_offsets_data;
const void *code_table_04b8c8_data;
const void *data_04d296_data;
const void *data_04d71c_data;
const void *code_table_04e1fa_data;
const void *data_04e430_data;
const void *camera_rate_targets_data;
const void *code_table_04e5ce_data;
const void *data_04ff14_data;
const void *code_table_04ff78_data;
const void *code_table_0515e4_data;
const void *boss_phase_angle_poses_data;
const void *horse_rider_substate_handlers_data;
const void *boss_first_group_angle_poses_data;
const void *code_table_055418_data;
const void *code_table_0558f2_data;
const void *animation_pairs_055b30_data;
const void *data_055b8c_data;
const void *code_table_056564_data;
const void *code_table_0569fa_data;
const void *data_057d6a_data;
const void *data_057e4e_data;
const void *code_table_05846a_data;
const void *horse_x_tables_data;
const void *data_0586b4_data;
const void *boss_part_poses_data;
const void *boss_part_nudges_data;
const void *boss_part_spreads_data;
const void *palette_banks_05c358_data;
const void *code_table_05d124_data;
const void *data_05d1ec_data;
const void *full_screen_tile_map_destination_data;
const void *metatile_attributes_05e1da_data;
const void *attribute_words_05e9da_data;
const void *sprite_stream_table_0673a4_data;
const void *player_records_data;
const void *data_067a06_data;
const void *mounted_boss_y_by_kind_data;
const void *horse_goal_tables_data;
const void *horse_y_tables_data;
const void *data_0682d6_data;
const void *data_06831e_data;
const void *palette_table_06d6c0_data;

/* the tables the game loads from its assets: their names, addresses, pointers and the bytes of
   their elements (the loader puts each element in the host's byte order) */
const game_table game_tables[] =
{
	{ "code_table_00158e", 0x00158Eu, &code_table_00158e_data, 4 },
	{ "eeprom_signature_entries", 0x001DC6u, &eeprom_signature_entries_data, 1 },
	{ "eeprom_signature_bytes", 0x001DC7u, &eeprom_signature_bytes_data, 1 },
	{ "star_scale_x_steps", 0x003012u, &star_scale_x_steps_data, 2 },
	{ "star_scale_y_steps", 0x003042u, &star_scale_y_steps_data, 2 },
	{ "demos", 0x00324Au, &demos_data, 4 },
	{ "demo_inputs", 0x003266u, &demo_inputs_data, 4 },
	{ "demo_input_stream_pointers", 0x00326Au, &demo_input_stream_pointers_data, 4 },
	{ "player_credits_addresses", 0x004834u, &player_credits_addresses_data, 4 },
	{ "code_table_004844", 0x004844u, &code_table_004844_data, 4 },
	{ "data_0049e8", 0x0049E8u, &data_0049e8_data, 4 },
	{ "area_bytes_004cf4", 0x004CF4u, &area_bytes_004cf4_data, 1 },
	{ "sprite_list_table_004cfc", 0x004CFCu, &sprite_list_table_004cfc_data, 4 },
	{ "data_0054e4", 0x0054E4u, &data_0054e4_data, 1 },
	{ "tally_player_texts", 0x0054F4u, &tally_player_texts_data, 4 },
	{ "data_00552c", 0x00552Cu, &data_00552c_data, 4 },
	{ "tally_name_texts", 0x00553Cu, &tally_name_texts_data, 4 },
	{ "tally_reward_texts", 0x00558Cu, &tally_reward_texts_data, 4 },
	{ "bounty_stage_reward_codes", 0x005720u, &bounty_stage_reward_codes_data, 1 },
	{ "bonus_hits_1up_text", 0x006DDCu, &bonus_hits_1up_text_data, 4 },
	{ "bonus_hits_p1_text_priority", 0x006DE0u, &bonus_hits_p1_text_priority_data, 1 },
	{ "bonus_hits_2up_text", 0x006DEAu, &bonus_hits_2up_text_data, 4 },
	{ "bonus_hits_p2_text_priority", 0x006DEEu, &bonus_hits_p2_text_priority_data, 1 },
	{ "bonus_hits_3up_text", 0x006DF8u, &bonus_hits_3up_text_data, 4 },
	{ "bonus_hits_p3_text_priority", 0x006DFCu, &bonus_hits_p3_text_priority_data, 1 },
	{ "bonus_hits_4up_text", 0x006E06u, &bonus_hits_4up_text_data, 4 },
	{ "bonus_hits_p4_text_priority", 0x006E0Au, &bonus_hits_p4_text_priority_data, 1 },
	{ "appear_position_tables", 0x0076F4u, &appear_position_tables_data, 4 },
	{ "data_0077ce", 0x0077CEu, &data_0077ce_data, 1 },
	{ "bonus_hit_counters", 0x0078C6u, &bonus_hit_counters_data, 4 },
	{ "object_by_status", 0x0078D6u, &object_by_status_data, 4 },
	{ "data_0078e6", 0x0078E6u, &data_0078e6_data, 1 },
	{ "data_0078ec", 0x0078ECu, &data_0078ec_data, 2 },
	{ "transition_object_y_by_angle", 0x0078EEu, &transition_object_y_by_angle_data, 2 },
	{ "transition_position_tables", 0x0079A8u, &transition_position_tables_data, 4 },
	{ "data_007b42", 0x007B42u, &data_007b42_data, 1 },
	{ "data_007b46", 0x007B46u, &data_007b46_data, 1 },
	{ "data_007b4e", 0x007B4Eu, &data_007b4e_data, 1 },
	{ "data_007b56", 0x007B56u, &data_007b56_data, 1 },
	{ "data_007b5e", 0x007B5Eu, &data_007b5e_data, 1 },
	{ "data_007b64", 0x007B64u, &data_007b64_data, 2 },
	{ "data_007b74", 0x007B74u, &data_007b74_data, 2 },
	{ "horse_rider_start_y_by_angle", 0x007B76u, &horse_rider_start_y_by_angle_data, 2 },
	{ "data_007bd4", 0x007BD4u, &data_007bd4_data, 1 },
	{ "boss_score_places", 0x007CEAu, &boss_score_places_data, 4 },
	{ "code_table_0087a6", 0x0087A6u, &code_table_0087a6_data, 4 },
	{ "rom_test_texts_7", 0x008FB4u, &rom_test_texts_7_data, 4 },
	{ "first_extend_line_tile_position", 0x008FD4u, &first_extend_line_tile_position_data, 4 },
	{ "font_table_0090e4", 0x0090E4u, &font_table_0090e4_data, 4 },
	{ "text_colour_pairs", 0x009858u, &text_colour_pairs_data, 1 },
	{ "char_group_background_fill_bytes", 0x009859u, &char_group_background_fill_bytes_data, 1 },
	{ "continue_panel_tile_addresses", 0x009940u, &continue_panel_tile_addresses_data, 4 },
	{ "big_digit_tile_codes", 0x00995Au, &big_digit_tile_codes_data, 1 },
	{ "game_texts", 0x00999Au, &game_texts_data, 4 },
	{ "data_009b8e", 0x009B8Eu, &data_009b8e_data, 4 },
	{ "rom_test_texts", 0x009C0Au, &rom_test_texts_data, 4 },
	{ "rom_test_texts_0", 0x009C4Au, &rom_test_texts_0_data, 4 },
	{ "stage_texts", 0x009D74u, &stage_texts_data, 4 },
	{ "stage_texts_2", 0x009E22u, &stage_texts_2_data, 4 },
	{ "stage_header_text_attribute", 0x009E26u, &stage_header_text_attribute_data, 1 },
	{ "stage_texts_33", 0x009F94u, &stage_texts_33_data, 4 },
	{ "data_00a768", 0x00A768u, &data_00a768_data, 4 },
	{ "data_00a76c", 0x00A76Cu, &data_00a76c_data, 4 },
	{ "data_00a770", 0x00A770u, &data_00a770_data, 4 },
	{ "data_00a774", 0x00A774u, &data_00a774_data, 4 },
	{ "ranking_texts", 0x00A778u, &ranking_texts_data, 4 },
	{ "data_00a7dc", 0x00A7DCu, &data_00a7dc_data, 4 },
	{ "data_00a7e0", 0x00A7E0u, &data_00a7e0_data, 4 },
	{ "data_00a7e4", 0x00A7E4u, &data_00a7e4_data, 4 },
	{ "data_00a7e8", 0x00A7E8u, &data_00a7e8_data, 4 },
	{ "data_00aa52", 0x00AA52u, &data_00aa52_data, 2 },
	{ "data_00aa68", 0x00AA68u, &data_00aa68_data, 4 },
	{ "data_00aa6c", 0x00AA6Cu, &data_00aa6c_data, 4 },
	{ "data_00aa70", 0x00AA70u, &data_00aa70_data, 4 },
	{ "data_00aa74", 0x00AA74u, &data_00aa74_data, 4 },
	{ "data_00aa78", 0x00AA78u, &data_00aa78_data, 4 },
	{ "data_00aa7c", 0x00AA7Cu, &data_00aa7c_data, 1 },
	{ "default_best_high_score", 0x00AC80u, &default_best_high_score_data, 4 },
	{ "high_score_texts", 0x00AF0Au, &high_score_texts_data, 4 },
	{ "data_00b8b2", 0x00B8B2u, &data_00b8b2_data, 4 },
	{ "data_00b8b6", 0x00B8B6u, &data_00b8b6_data, 4 },
	{ "data_00b8ba", 0x00B8BAu, &data_00b8ba_data, 4 },
	{ "data_00b8be", 0x00B8BEu, &data_00b8be_data, 4 },
	{ "data_00b8c2", 0x00B8C2u, &data_00b8c2_data, 4 },
	{ "data_00b8c6", 0x00B8C6u, &data_00b8c6_data, 4 },
	{ "data_00c2b8", 0x00C2B8u, &data_00c2b8_data, 4 },
	{ "data_00c2bc", 0x00C2BCu, &data_00c2bc_data, 4 },
	{ "data_00c2c0", 0x00C2C0u, &data_00c2c0_data, 4 },
	{ "data_00c2c4", 0x00C2C4u, &data_00c2c4_data, 4 },
	{ "data_00c2c8", 0x00C2C8u, &data_00c2c8_data, 4 },
	{ "data_00c2cc", 0x00C2CCu, &data_00c2cc_data, 4 },
	{ "data_00c2d0", 0x00C2D0u, &data_00c2d0_data, 4 },
	{ "data_00c2d4", 0x00C2D4u, &data_00c2d4_data, 4 },
	{ "data_00c2d8", 0x00C2D8u, &data_00c2d8_data, 4 },
	{ "data_00c2dc", 0x00C2DCu, &data_00c2dc_data, 4 },
	{ "data_00c2e0", 0x00C2E0u, &data_00c2e0_data, 4 },
	{ "data_00c6c4", 0x00C6C4u, &data_00c6c4_data, 4 },
	{ "data_00ca54", 0x00CA54u, &data_00ca54_data, 4 },
	{ "palette_banks_00ce52", 0x00CE52u, &palette_banks_00ce52_data, 4 },
	{ "palette_step_bits_00d000", 0x00D000u, &palette_step_bits_00d000_data, 2 },
	{ "palette_step_bits_00d046", 0x00D046u, &palette_step_bits_00d046_data, 2 },
	{ "palette_table_00d16a", 0x00D16Au, &palette_table_00d16a_data, 4 },
	{ "palette_table_00d18a", 0x00D18Au, &palette_table_00d18a_data, 4 },
	{ "palette_table_00d3c2", 0x00D3C2u, &palette_table_00d3c2_data, 4 },
	{ "palette_table_00d8e2", 0x00D8E2u, &palette_table_00d8e2_data, 4 },
	{ "rank_bases", 0x011D8Cu, &rank_bases_data, 1 },
	{ "rank_steps", 0x011D94u, &rank_steps_data, 4 },
	{ "area_bytes_012fbc", 0x012FBCu, &area_bytes_012fbc_data, 1 },
	{ "scale_table", 0x0134C0u, &scale_table_data, 2 },
	{ "code_table_013956", 0x013956u, &code_table_013956_data, 4 },
	{ "object_slot_run_starts", 0x013FB4u, &object_slot_run_starts_data, 4 },
	{ "object_slot_run_ends", 0x013FB8u, &object_slot_run_ends_data, 4 },
	{ "damage_player_by_hit_mask", 0x014132u, &damage_player_by_hit_mask_data, 1 },
	{ "player_object_addresses", 0x0146ACu, &player_object_addresses_data, 4 },
	{ "angle_table", 0x0147FAu, &angle_table_data, 1 },
	{ "object_part_counts", 0x015128u, &object_part_counts_data, 1 },
	{ "wave_scripts", 0x015FECu, &wave_scripts_data, 4 },
	{ "code_table_0179ca", 0x0179CAu, &code_table_0179ca_data, 4 },
	{ "code_table_0179e8", 0x0179E8u, &code_table_0179e8_data, 4 },
	{ "code_table_017aea", 0x017AEAu, &code_table_017aea_data, 4 },
	{ "code_table_017b24", 0x017B24u, &code_table_017b24_data, 4 },
	{ "code_table_017c8c", 0x017C8Cu, &code_table_017c8c_data, 4 },
	{ "data_017ed0", 0x017ED0u, &data_017ed0_data, 4 },
	{ "test_mode_item_handlers", 0x01800Cu, &test_mode_item_handlers_data, 4 },
	{ "data_0180b4", 0x0180B4u, &data_0180b4_data, 4 },
	{ "first_extend_score_by_setting", 0x0180B8u, &first_extend_score_by_setting_data, 4 },
	{ "data_01814c", 0x01814Cu, &data_01814c_data, 1 },
	{ "fourth_option_extra_values", 0x01814Du, &fourth_option_extra_values_data, 1 },
	{ "code_table_01821c", 0x01821Cu, &code_table_01821c_data, 4 },
	{ "code_table_018686", 0x018686u, &code_table_018686_data, 4 },
	{ "data_01879e", 0x01879Eu, &data_01879e_data, 2 },
	{ "code_table_018a58", 0x018A58u, &code_table_018a58_data, 4 },
	{ "code_table_018aa6", 0x018AA6u, &code_table_018aa6_data, 4 },
	{ "code_table_018ae2", 0x018AE2u, &code_table_018ae2_data, 4 },
	{ "data_018c50", 0x018C50u, &data_018c50_data, 4 },
	{ "code_table_018e5a", 0x018E5Au, &code_table_018e5a_data, 4 },
	{ "code_table_018f50", 0x018F50u, &code_table_018f50_data, 4 },
	{ "code_table_019384", 0x019384u, &code_table_019384_data, 4 },
	{ "code_table_019394", 0x019394u, &code_table_019394_data, 4 },
	{ "code_table_0193a4", 0x0193A4u, &code_table_0193a4_data, 4 },
	{ "code_table_0193b4", 0x0193B4u, &code_table_0193b4_data, 4 },
	{ "data_019ad0", 0x019AD0u, &data_019ad0_data, 1 },
	{ "eeprom_image_checksum_last_byte", 0x019AD1u, &eeprom_image_checksum_last_byte_data, 1 },
	{ "data_019ad2", 0x019AD2u, &data_019ad2_data, 4 },
	{ "bit_masks_01e57a", 0x01E57Au, &bit_masks_01e57a_data, 2 },
	{ "player_slot_addresses", 0x01E910u, &player_slot_addresses_data, 4 },
	{ "data_0203a2", 0x0203A2u, &data_0203a2_data, 2 },
	{ "code_table_020f52", 0x020F52u, &code_table_020f52_data, 4 },
	{ "data_0210a0", 0x0210A0u, &data_0210a0_data, 1 },
	{ "code_table_021a86", 0x021A86u, &code_table_021a86_data, 4 },
	{ "code_table_0222be", 0x0222BEu, &code_table_0222be_data, 4 },
	{ "data_0225a0", 0x0225A0u, &data_0225a0_data, 2 },
	{ "target_search_window_offsets", 0x0225A2u, &target_search_window_offsets_data, 2 },
	{ "data_02269e", 0x02269Eu, &data_02269e_data, 1 },
	{ "data_02279a", 0x02279Au, &data_02279a_data, 2 },
	{ "enemy_walk_fall_probe_offsets", 0x02279Cu, &enemy_walk_fall_probe_offsets_data, 2 },
	{ "dynamite_hit_countdown_tables", 0x022900u, &dynamite_hit_countdown_tables_data, 4 },
	{ "data_022a62", 0x022A62u, &data_022a62_data, 2 },
	{ "boss_wave_probe_offsets", 0x022A64u, &boss_wave_probe_offsets_data, 2 },
	{ "code_table_023080", 0x023080u, &code_table_023080_data, 4 },
	{ "enemy_aim_pattern_tables", 0x023282u, &enemy_aim_pattern_tables_data, 4 },
	{ "data_0232a2", 0x0232A2u, &data_0232a2_data, 4 },
	{ "data_0232de", 0x0232DEu, &data_0232de_data, 1 },
	{ "code_table_023352", 0x023352u, &code_table_023352_data, 4 },
	{ "data_0234ee", 0x0234EEu, &data_0234ee_data, 1 },
	{ "scale_steps_0238d2", 0x0238D2u, &scale_steps_0238d2_data, 1 },
	{ "data_0246c8", 0x0246C8u, &data_0246c8_data, 2 },
	{ "random_x_band_ends", 0x0246CAu, &random_x_band_ends_data, 2 },
	{ "data_02711c", 0x02711Cu, &data_02711c_data, 4 },
	{ "code_table_0276a6", 0x0276A6u, &code_table_0276a6_data, 4 },
	{ "code_table_02794c", 0x02794Cu, &code_table_02794c_data, 4 },
	{ "code_table_02879c", 0x02879Cu, &code_table_02879c_data, 4 },
	{ "data_02895e", 0x02895Eu, &data_02895e_data, 1 },
	{ "code_table_0292ba", 0x0292BAu, &code_table_0292ba_data, 4 },
	{ "spawned_object_default_flags", 0x029990u, &spawned_object_default_flags_data, 2 },
	{ "spawned_object_rest_y", 0x029992u, &spawned_object_rest_y_data, 2 },
	{ "code_table_029b1c", 0x029B1Cu, &code_table_029b1c_data, 4 },
	{ "scale_step_table_04133c", 0x04133Cu, &scale_step_table_04133c_data, 4 },
	{ "scenery_zoom_wobble_indexes", 0x041348u, &scenery_zoom_wobble_indexes_data, 1 },
	{ "code_table_0416ba", 0x0416BAu, &code_table_0416ba_data, 4 },
	{ "data_04175e", 0x04175Eu, &data_04175e_data, 1 },
	{ "data_04246c", 0x04246Cu, &data_04246c_data, 1 },
	{ "data_0424b6", 0x0424B6u, &data_0424b6_data, 1 },
	{ "child_script_table_0428a8", 0x0428A8u, &child_script_table_0428a8_data, 4 },
	{ "start_values_044a2e", 0x044A2Eu, &start_values_044a2e_data, 2 },
	{ "object_start_rest_y", 0x044A30u, &object_start_rest_y_data, 2 },
	{ "object_start_attack", 0x044A32u, &object_start_attack_data, 1 },
	{ "data_044af6", 0x044AF6u, &data_044af6_data, 2 },
	{ "table_setup_object_rest_y", 0x044AF8u, &table_setup_object_rest_y_data, 2 },
	{ "table_setup_object_attack", 0x044AFAu, &table_setup_object_attack_data, 1 },
	{ "data_044d3a", 0x044D3Au, &data_044d3a_data, 2 },
	{ "projectile_rest_y", 0x044D3Cu, &projectile_rest_y_data, 2 },
	{ "projectile_attack", 0x044D3Eu, &projectile_attack_data, 1 },
	{ "box_0459d6", 0x0459D6u, &box_0459d6_data, 2 },
	{ "rider_physics_probe_offsets", 0x0459D8u, &rider_physics_probe_offsets_data, 2 },
	{ "code_table_0459de", 0x0459DEu, &code_table_0459de_data, 4 },
	{ "data_047e52", 0x047E52u, &data_047e52_data, 2 },
	{ "enemy_spawn_y_offset", 0x047E54u, &enemy_spawn_y_offset_data, 2 },
	{ "rider_mount_point_offsets", 0x0483B4u, &rider_mount_point_offsets_data, 1 },
	{ "rider_mount_y_by_facing", 0x0483B5u, &rider_mount_y_by_facing_data, 1 },
	{ "data_0483d4", 0x0483D4u, &data_0483d4_data, 1 },
	{ "bit_masks_0489b2", 0x0489B2u, &bit_masks_0489b2_data, 2 },
	{ "box_04912e", 0x04912Eu, &box_04912e_data, 2 },
	{ "rider_collision_probe_offsets", 0x049130u, &rider_collision_probe_offsets_data, 2 },
	{ "code_table_049136", 0x049136u, &code_table_049136_data, 4 },
	{ "data_04ac88", 0x04AC88u, &data_04ac88_data, 2 },
	{ "data_04afbe", 0x04AFBEu, &data_04afbe_data, 2 },
	{ "enemy_action_probe_offsets", 0x04AFC0u, &enemy_action_probe_offsets_data, 2 },
	{ "code_table_04afc6", 0x04AFC6u, &code_table_04afc6_data, 4 },
	{ "data_04b612", 0x04B612u, &data_04b612_data, 2 },
	{ "data_04b8c0", 0x04B8C0u, &data_04b8c0_data, 2 },
	{ "rider_state_probe_offsets", 0x04B8C2u, &rider_state_probe_offsets_data, 2 },
	{ "code_table_04b8c8", 0x04B8C8u, &code_table_04b8c8_data, 4 },
	{ "data_04d296", 0x04D296u, &data_04d296_data, 1 },
	{ "data_04d71c", 0x04D71Cu, &data_04d71c_data, 2 },
	{ "code_table_04e1fa", 0x04E1FAu, &code_table_04e1fa_data, 4 },
	{ "data_04e430", 0x04E430u, &data_04e430_data, 2 },
	{ "camera_rate_targets", 0x04E432u, &camera_rate_targets_data, 2 },
	{ "code_table_04e5ce", 0x04E5CEu, &code_table_04e5ce_data, 4 },
	{ "data_04ff14", 0x04FF14u, &data_04ff14_data, 4 },
	{ "code_table_04ff78", 0x04FF78u, &code_table_04ff78_data, 4 },
	{ "code_table_0515e4", 0x0515E4u, &code_table_0515e4_data, 4 },
	{ "boss_phase_angle_poses", 0x053E22u, &boss_phase_angle_poses_data, 4 },
	{ "horse_rider_substate_handlers", 0x053EC4u, &horse_rider_substate_handlers_data, 4 },
	{ "boss_first_group_angle_poses", 0x0546F8u, &boss_first_group_angle_poses_data, 4 },
	{ "code_table_055418", 0x055418u, &code_table_055418_data, 4 },
	{ "code_table_0558f2", 0x0558F2u, &code_table_0558f2_data, 4 },
	{ "animation_pairs_055b30", 0x055B30u, &animation_pairs_055b30_data, 4 },
	{ "data_055b8c", 0x055B8Cu, &data_055b8c_data, 4 },
	{ "code_table_056564", 0x056564u, &code_table_056564_data, 4 },
	{ "code_table_0569fa", 0x0569FAu, &code_table_0569fa_data, 4 },
	{ "data_057d6a", 0x057D6Au, &data_057d6a_data, 2 },
	{ "data_057e4e", 0x057E4Eu, &data_057e4e_data, 2 },
	{ "code_table_05846a", 0x05846Au, &code_table_05846a_data, 4 },
	{ "horse_x_tables", 0x05866Cu, &horse_x_tables_data, 4 },
	{ "data_0586b4", 0x0586B4u, &data_0586b4_data, 2 },
	{ "boss_part_poses", 0x058F9Au, &boss_part_poses_data, 10 },
	{ "boss_part_nudges", 0x058FEAu, &boss_part_nudges_data, 4 },
	{ "boss_part_spreads", 0x05900Au, &boss_part_spreads_data, 4 },
	{ "palette_banks_05c358", 0x05C358u, &palette_banks_05c358_data, 4 },
	{ "code_table_05d124", 0x05D124u, &code_table_05d124_data, 4 },
	{ "data_05d1ec", 0x05D1ECu, &data_05d1ec_data, 2 },
	{ "full_screen_tile_map_destination", 0x05D4FEu, &full_screen_tile_map_destination_data, 4 },
	{ "metatile_attributes_05e1da", 0x05E1DAu, &metatile_attributes_05e1da_data, 1 },
	{ "attribute_words_05e9da", 0x05E9DAu, &attribute_words_05e9da_data, 2 },
	{ "sprite_stream_table_0673a4", 0x0673A4u, &sprite_stream_table_0673a4_data, 4 },
	{ "player_records", 0x06797Eu, &player_records_data, 4 },
	{ "data_067a06", 0x067A06u, &data_067a06_data, 2 },
	{ "mounted_boss_y_by_kind", 0x067A08u, &mounted_boss_y_by_kind_data, 2 },
	{ "horse_goal_tables", 0x067A16u, &horse_goal_tables_data, 4 },
	{ "horse_y_tables", 0x067A76u, &horse_y_tables_data, 4 },
	{ "data_0682d6", 0x0682D6u, &data_0682d6_data, 2 },
	{ "data_06831e", 0x06831Eu, &data_06831e_data, 4 },
	{ "palette_table_06d6c0", 0x06D6C0u, &palette_table_06d6c0_data, 4 },
};

const size_t game_table_count = 254;
