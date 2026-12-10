#pragma once
#include "../../inc/types.h"
#include "time_stop_controller.h"
#include <vector>
class KeyInputConfig;
struct StringPairSettingDBRow;
// Archived experiment. Original ZaWarudo V1.3 under SHVDNE owns time stop.
// Not a saved setting: loading old configuration must not start a second core.
constexpr bool EntInternalTimeStopEnabled=false;
void update_time_stop();
void reset_time_stop();
void clear_time_stop(const char* reason);
void set_time_stop(bool enabled);
bool time_stop_world_active();
bool time_stop_entity_frozen(Entity entity);
std::uint32_t time_stop_logical_clock(std::uint32_t real);
void process_time_stop_menu();
void install_time_stop_key_defaults(KeyInputConfig*);
void add_time_stop_settings(std::vector<StringPairSettingDBRow>*);
void load_time_stop_settings(std::vector<StringPairSettingDBRow>*);
void time_stop_hotkey_action(int action);
void restore_time_stop_clock();
