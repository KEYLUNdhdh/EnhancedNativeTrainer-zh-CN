/*
Part of the Enhanced Native Trainer project.
https://github.com/gtav-ent/GTAV-EnhancedNativeTrainer
*/

#pragma once

#include <string>
#include <vector>

/**
Load user-supplied translations from "Enhanced Native Trainer\translation.ini".
If the file does not exist, tr() simply returns English defaults for everything.
*/
void load_translations();

/**
Look up a translated string by label.

Returns the value from translation.ini for `key` if present and non-empty;
otherwise returns `englishDefault`. The first time a given `key` is seen,
it is written out to translation.ini as `key=englishDefault` so the file
is self-populating - a translator can open it and see every label paired
with its English text, ready to edit.
*/
std::string tr(const std::string& key, const std::string& englishDefault);

// For a specific caption table only. Never call this on engine identifiers or
// arbitrary HUD strings. The caller supplies the table's stable namespace.
inline std::string tr_caption(const std::string& scope, const std::string& english){
	return english.empty() ? english : tr(scope + "." + english, english);
}

// Called when constructing a menu, after load_translations(). Return an owned
// copy so SelectFromListMenuItem uses its owning constructor, while the source
// table remains usable for comparisons, persistence and game-native arguments.
template<class Captions>
inline std::vector<std::string> tr_captions(const std::string& scope, const Captions& captions){
	std::vector<std::string> result;
	for(const auto& caption : captions) result.push_back(tr_caption(scope, caption));
	return result;
}
