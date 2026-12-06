#pragma once
#include "../../inc/types.h"
#include <cstdint>
#include <vector>
struct StringPairSettingDBRow;
class KeyInputConfig;
extern bool featureRopeGun;
void update_rope_gun(bool offline=true);
bool rope_gun_suppresses_fire();
void suppress_rope_gun_fire();
void set_rope_gun(bool enabled);
void clear_rope_gun(const char* reason);
void reset_rope_gun();
void process_rope_gun_menu();
void add_rope_gun_settings(std::vector<StringPairSettingDBRow>* rows);
void load_rope_gun_settings(std::vector<StringPairSettingDBRow>* rows);
int rope_gun_setting(int setting);
void set_rope_gun_setting(int setting,int value);
std::vector<std::uint64_t> rope_gun_ids();
std::uint64_t rope_gun_selected();
bool select_rope_gun_id(std::uint64_t id);
double rope_gun_length(std::uint64_t id);
int rope_gun_endpoint_type(std::uint64_t id,bool second);
bool set_rope_gun_length(double length);
void rope_gun_action(int action);
void install_rope_key_defaults(KeyInputConfig* config);
bool rope_action_held(int action);
std::uint64_t rope_keys_signature();
bool rope_controls_blocked();
