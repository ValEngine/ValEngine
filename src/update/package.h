// What a release offers to who already has the game: update.txt, which tools/dev.ps1 package writes, and the packages it names. Only rules and files:
// nothing here uses the network.
#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace update {

using Version = std::array<int, 4>;
std::optional<Version> readVersion(const std::string& text);  // "1.14.00.6051500"
std::string shortVersion(const Version& v);                    // "1.14.00", which is also the tag of the release, after a "v"

struct Package {
    std::string name, sha256;  // in small letters
    uint64_t size = 0;
};

struct Offer {
    Version version{};
    std::string versionText, runtime;  // runtime: which .NET comes with the whole package
    Package programs, whole;           // programs: without .NET
};
std::optional<Offer> readOffer(const std::string& text);  // none if anything in it is not as expected

std::string sha256Of(const std::filesystem::path& file);  // empty when it cannot be read

// Where an entry of a package goes, inside play/next. Empty: it does not go in. None: the package is refused.
std::optional<std::string> placeOf(const std::string& entry);

}
