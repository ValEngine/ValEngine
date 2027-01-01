// Puts play/next in the place of what is there, and brings the previous version back when the new one does not open. What is replaced goes to
// play/previous and stays there until the next update.
//   play/next/app   the folder of the game     play/next/root   next to the launcher     play/next/data   files read from the game (tools/dev.ps1 publish)
#pragma once
#include <filesystem>
#include <string>

namespace update {

// root: where the launcher is. False: nothing was installed; what could not go in stays in play/next, and the game as it was.
bool install(const std::filesystem::path& root);
bool isOnTrial(const std::filesystem::path& root);  // installed, and not open yet
void goBack(const std::filesystem::path& root);

// For the game: it opened, so it stays. Returns the version that did not open, if the launcher has just gone back from one.
std::string opened(const std::filesystem::path& play);

}
