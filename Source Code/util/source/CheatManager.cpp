/* Copyright (C) 2025 etaHEN / LightningMods

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING. If not, see
<http://www.gnu.org/licenses/>.  */

#include "../include/CheatManager.hpp"
#include "../include/onion_proc_dmap.h"
#include <cerrno>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>

CheatCache cache;
static GameCheat *currentGameCheat = nullptr;
static uint64_t xml_generation = 0;
static std::unordered_map<std::string, std::vector<std::string>> xml_index;
static bool xml_index_ready = false;
static void rebuild_xml_index();
void CheatManager::InvalidateExternalXmlCache() {
  rebuild_xml_index();
  ++xml_generation;
}
struct CheatSubmission {
  uint64_t commit_time;
  int source;
};
static std::unordered_map<std::string, CheatSubmission> cheat_submissions;

// kadorna1: each downloaded manifest records the upstream commit time of
// individual files. ZIP entry times cannot establish which cheat is newer.
static void load_cheat_submissions() {
  cheat_submissions.clear();
  for (int source = 0; source < 6; ++source) {
    std::ifstream manifest("/data/etaHEN/cheat_manifest_" +
                           std::to_string(source) + ".tsv");
    std::string line;
    if (!std::getline(manifest, line) ||
        line != "# source=" + std::to_string(source))
      continue;
    while (std::getline(manifest, line)) {
      if (line.empty() || line[0] == '#') continue;
      size_t tab = line.find('\t');
      if (tab == std::string::npos) continue;
      std::string key = line.substr(0, tab);
      char *end = nullptr;
      uint64_t timestamp = strtoull(line.c_str() + tab + 1, &end, 10);
      if (!timestamp || !end || *end != '\0') continue;
      cheat_submissions[key] = {timestamp, source};
    }
  }
}

static CheatSubmission submission_for(const std::string &path) {
  size_t folder = path.rfind("/cheats/");
  if (folder == std::string::npos) return {0, 99};
  std::string key = path.substr(folder + 8);
  auto found = cheat_submissions.find(key);
  if (found != cheat_submissions.end()) return found->second;
  // spfi970's archive can contain several MC4 files; all share the RAR's
  // upstream commit time and a stable suffix derived from its relative path.
  size_t marker = key.rfind("_spfi");
  if (marker != std::string::npos && key.size() >= marker + 17 &&
      key.compare(key.size() - 4, 4, ".mc4") == 0) {
    std::string hash = key.substr(marker + 1, 12);
    found = cheat_submissions.find(hash);
    if (found != cheat_submissions.end()) return found->second;
  }
  return {0, 99};
}

static bool newer_cheat(const std::string &candidate,
                        const std::string &current) {
  CheatSubmission a = submission_for(candidate), b = submission_for(current);
  if (a.commit_time != b.commit_time) return a.commit_time > b.commit_time;
  if (a.source != b.source) return a.source < b.source;
  return candidate < current;
}

static bool parse_hex_address(const std::string &text, uint64_t &out) {
  if (text.empty() || text[0] == '-') return false;
  errno = 0;
  char *end = nullptr;
  unsigned long long value = strtoull(text.c_str(), &end, 16);
  if (errno != 0 || end == text.c_str() || *end != '\0') return false;
  out = value;
  return true;
}

static bool parse_hex_bytes(const std::string &text, ByteArray &out,
                            size_t max_bytes = 0x10000) {
  std::string hex;
  hex.reserve(text.size());
  for (char c : text) {
    if (std::isspace(static_cast<unsigned char>(c)) || c == '-' || c == ':')
      continue;
    hex.push_back(c);
  }
  if (hex.rfind("0x", 0) == 0 || hex.rfind("0X", 0) == 0)
    hex.erase(0, 2);
  if (hex.empty() || (hex.size() + 1) / 2 > max_bytes) return false;
  if (hex.size() & 1) hex.insert(hex.begin(), '0');
  out.clear();
  out.reserve(hex.size() / 2);
  for (size_t i = 0; i < hex.size(); i += 2) {
    int hi = std::isxdigit(static_cast<unsigned char>(hex[i]))
                 ? CheatManager::Converters::ascii2val(hex[i]) : -1;
    int lo = std::isxdigit(static_cast<unsigned char>(hex[i + 1]))
                 ? CheatManager::Converters::ascii2val(hex[i + 1]) : -1;
    if (hi < 0 || lo < 0) { out.clear(); return false; }
    out.push_back(static_cast<uint8_t>((hi << 4) | lo));
  }
  return true;
}

// PS-Game-Patch/Itemzflow and CheatRunner share the Patch/Metadata/Line XML
// envelope. Keep each source in its own directory; never overwrite a local
// patch or silently apply a line type that was not parsed.
static bool parse_patch_value(std::string type, const std::string &value,
                              ByteArray &out) {
  std::transform(type.begin(), type.end(), type.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  if (type == "byte" || type == "bytes" || type == "bytes8")
    return parse_hex_bytes(value, out, 4096);
  if (type == "bytes16" || type == "bytes32" || type == "bytes64") {
    const size_t width = type == "bytes16" ? 2 : type == "bytes32" ? 4 : 8;
    errno = 0;
    char *end = nullptr;
    unsigned long long n = strtoull(value.c_str(), &end, 0);
    if (errno || end == value.c_str() || *end ||
        (width < 8 && n >= (1ULL << (width * 8)))) return false;
    out.resize(width);
    for (size_t i = 0; i < width; ++i) out[i] = n >> (i * 8);
    return true;
  }
  if (type == "float32" || type == "float64") {
    errno = 0;
    char *end = nullptr;
    double n = strtod(value.c_str(), &end);
    if (errno || end == value.c_str() || *end || !std::isfinite(n)) return false;
    if (type == "float32") {
      float f = static_cast<float>(n);
      if (!std::isfinite(f)) return false;
      out.resize(sizeof(f)); memcpy(out.data(), &f, sizeof(f));
    } else {
      out.resize(sizeof(n)); memcpy(out.data(), &n, sizeof(n));
    }
    return true;
  }
  if (type == "utf8" || type == "utf16") {
    if (value.size() > 2048) return false;
    out.clear();
    if (type == "utf8") {
      out.assign(value.begin(), value.end()); out.push_back(0);
    } else {
      // XML is UTF-8. Convert code points into UTF-16LE, including surrogate
      // pairs, rather than inserting zero bytes between UTF-8 code units.
      for (size_t i = 0; i < value.size();) {
        uint32_t cp = static_cast<uint8_t>(value[i++]);
        int extra = cp < 0x80 ? 0 : (cp & 0xe0) == 0xc0 ? 1 :
                    (cp & 0xf0) == 0xe0 ? 2 : (cp & 0xf8) == 0xf0 ? 3 : -1;
        if (extra < 0 || i + extra > value.size()) return false;
        cp &= extra == 0 ? 0x7f : extra == 1 ? 0x1f :
              extra == 2 ? 0x0f : 0x07;
        while (extra--) {
          uint8_t next = static_cast<uint8_t>(value[i++]);
          if ((next & 0xc0) != 0x80) return false;
          cp = (cp << 6) | (next & 0x3f);
        }
        if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) return false;
        auto word = [&](uint16_t w) {
          out.push_back(static_cast<uint8_t>(w)); out.push_back(w >> 8);
        };
        if (cp < 0x10000) word(cp);
        else { cp -= 0x10000; word(0xd800 | (cp >> 10));
               word(0xdc00 | (cp & 0x3ff)); }
      }
      out.push_back(0); out.push_back(0);
    }
    return true;
  }
  return false;
}

static bool parse_mask_pattern(const std::string &src, ByteArray &pattern,
                               ByteArray &wildcard) {
  pattern.clear(); wildcard.clear();
  for (size_t i = 0; i < src.size();) {
    if (std::isspace(static_cast<unsigned char>(src[i]))) { ++i; continue; }
    if (i + 1 >= src.size() || pattern.size() >= 4096) return false;
    if (src[i] == '?' && src[i+1] == '?') {
      pattern.push_back(0); wildcard.push_back(1); i += 2; continue;
    }
    if (!std::isxdigit(static_cast<unsigned char>(src[i])) ||
        !std::isxdigit(static_cast<unsigned char>(src[i+1]))) return false;
    pattern.push_back((CheatManager::Converters::ascii2val(src[i]) << 4) |
                      CheatManager::Converters::ascii2val(src[i+1]));
    wildcard.push_back(0); i += 2;
  }
  return !pattern.empty() &&
         std::any_of(wildcard.begin(), wildcard.end(), [](uint8_t b){return !b;});
}

static GameCheat *load_patch_xml(const std::string &path,
                                 const std::string &title,
                                 const std::string &version, GameCheat *game) {
  struct stat st{};
  if (stat(path.c_str(), &st) || st.st_size <= 0 || st.st_size > 2*1024*1024)
    return game;
  pugi::xml_document doc;
  if (!doc.load_file(path.c_str())) return game;
  pugi::xml_node root = doc.child("Patch");
  if (!root) {
    if (doc.child("Trainer") &&
        (std::filesystem::path(path).filename().string().find(version) !=
             std::string::npos ||
         std::filesystem::path(path).stem().string() == title)) {
      std::ifstream input(path, std::ios::binary);
      std::string xml((std::istreambuf_iterator<char>(input)),
                      std::istreambuf_iterator<char>());
      return CheatManager::CheatManagerFormats::ParseXMLCheat(xml, game);
    }
    return game;
  }
  bool matches = false;
  for (pugi::xml_node id = root.child("TitleID").child("ID"); id;
       id = id.next_sibling("ID"))
    matches |= title == id.text().as_string();
  if (!matches) return game;
  for (pugi::xml_node meta = root.child("Metadata"); meta;
       meta = meta.next_sibling("Metadata")) {
    const std::string app_ver = meta.attribute("AppVer").as_string();
    if (app_ver != version && app_ver != "mask") continue;
    CheatInfo info{};
    info.name = meta.attribute("Name").as_string();
    info.description = meta.attribute("Note").as_string();
    info.module_name = meta.attribute("AppElf").as_string("eboot.bin");
    if (info.name.empty() || info.module_name.empty()) continue;
    uint64_t image_base = 0;
    std::string base_text = meta.attribute("ImageBase").as_string();
    if (!base_text.empty() && !parse_hex_address(base_text, image_base)) continue;
    bool valid = true;
    for (pugi::xml_node line = meta.child("PatchList").child("Line"); line;
         line = line.next_sibling("Line")) {
      CheatMemory mem{};
      std::string type = line.attribute("Type").as_string();
      std::string addr = line.attribute("Address").as_string();
      std::string value = line.attribute("Value").as_string();
      if (type == "mask" || type == "mask_jump32") {
        mem.addressKind = type == "mask" ? CheatMemory::MASK
                                          : CheatMemory::MASK_JUMP32;
        if (!parse_mask_pattern(addr, mem.pattern, mem.wildcard) ||
            !parse_hex_bytes(value, mem.On, 4096)) { valid = false; break; }
        std::string offset = line.attribute("Offset").as_string("0");
        char *end = nullptr; errno = 0;
        long parsed = strtol(offset.c_str(), &end, 0);
        if (errno || *end || parsed < -0x100000 || parsed > 0x100000) {
          valid = false; break;
        }
        mem.patternOffset = static_cast<int>(parsed);
        if (type == "mask_jump32") {
          std::string target = line.attribute("Target").as_string();
          if (!parse_mask_pattern(target, mem.targetPattern,
                                  mem.targetWildcard)) { valid = false; break; }
          mem.jumpSize = line.attribute("Size").as_int(5);
          if (mem.jumpSize < 5 || mem.jumpSize > 64) { valid = false; break; }
        }
      } else {
        uint64_t address = 0;
        if (!parse_hex_address(addr, address) || address < image_base ||
            !parse_patch_value(type, value, mem.On)) { valid = false; break; }
        mem.Offset = image_base ? address - image_base : address;
        mem.absolute = image_base == 0;
      }
      mem.restoreOriginal = true;
      info.mods.push_back(std::move(mem));
    }
    if (!valid || info.mods.empty()) {
      etaHEN_log("Skipping unsupported/invalid XML patch %s in %s",
                 info.name.c_str(), path.c_str());
      continue;
    }
    if (!game) {
      game = new GameCheat{};
      game->name = meta.attribute("Title").as_string(title.c_str());
      game->masterCodeId = -1;
    }
    std::string author = meta.attribute("Author").as_string();
    if (!author.empty()) game->authors.push_back(author);
    info.name = "[XML] " + info.name;
    game->cheats.push_back(std::move(info));
  }
  return game;
}

static void rebuild_xml_index() {
  std::unordered_map<std::string, std::vector<std::string>> fresh;
  size_t files = 0;
  const char *paths[] = {
    "/data/etaHEN/patches/sources",
    "/data/etaHEN/patches/xml_prospero", "/data/etaHEN/patches/xml",
    "/data/user/patches/xml_prospero", "/data/user/patches/xml_orbis",
    "/data/cheatrunner/patches/xml_prospero", "/data/cheatrunner/patches/xml",
    "/user/data/GoldHEN/patches/xml", "/data/etaHEN/cheats/xml"
  };
  for (const char *base : paths) {
    std::error_code ec;
    if (!std::filesystem::is_directory(base, ec)) continue;
    std::filesystem::recursive_directory_iterator it(base,
        std::filesystem::directory_options::skip_permission_denied, ec), end;
    for (; it != end && !ec; it.increment(ec)) {
      if (it.depth() > 4) { it.disable_recursion_pending(); continue; }
      std::string filename = it->path().filename().string();
      if (it->is_directory(ec) && filename.rfind('.', 0) == 0) {
        it.disable_recursion_pending(); continue;
      }
      if (!it->is_regular_file(ec)) continue;
      std::string ext = it->path().extension().string();
      std::transform(ext.begin(), ext.end(), ext.begin(),
                     [](unsigned char c){return std::tolower(c);});
      if (ext != ".xml") continue;
      struct stat st{};
      std::string path = it->path().string();
      if (stat(path.c_str(), &st) || st.st_size <= 0 ||
          st.st_size > 2*1024*1024 || ++files > 12000) continue;
      pugi::xml_document doc;
      if (!doc.load_file(path.c_str())) continue;
      if (pugi::xml_node root = doc.child("Patch")) {
        for (pugi::xml_node id = root.child("TitleID").child("ID"); id;
             id = id.next_sibling("ID")) {
          std::string tid = id.text().as_string();
          if (tid.size() == 9) fresh[tid].push_back(path);
        }
      } else if (doc.child("Trainer") && filename.size() >= 9) {
        std::string tid = filename.substr(0, 9);
        if (tid.rfind("PPSA", 0) == 0 || tid.rfind("CUSA", 0) == 0)
          fresh[tid].push_back(path);
      }
    }
  }
  xml_index.swap(fresh);
  xml_index_ready = true;
  etaHEN_log("Indexed %zu XML patch files for %zu titles", files,
             xml_index.size());
}

static GameCheat *load_external_xml(const std::string &title,
                                    const std::string &version, GameCheat *game) {
  if (game && game->externalXmlLoaded) {
    if (game->xmlGeneration == xml_generation) return game;
    if (std::any_of(game->cheats.begin(), game->cheats.end(),
        [](const CheatInfo &c) {
          return c.enabled && c.name.rfind("[XML] ", 0) == 0;
        })) return game;
    game->cheats.erase(std::remove_if(game->cheats.begin(), game->cheats.end(),
        [](const CheatInfo &c) {
          return c.name.rfind("[XML] ", 0) == 0;
        }), game->cheats.end());
    game->externalXmlLoaded = false;
  }
  if (!xml_index_ready) rebuild_xml_index();
  std::unordered_set<std::string> visited;
  auto found = xml_index.find(title);
  if (found != xml_index.end()) {
    for (const std::string &path : found->second) {
      if (visited.insert(path).second)
        game = load_patch_xml(path, title, version, game);
    }
  }
  if (game) { game->externalXmlLoaded = true;
              game->xmlGeneration = xml_generation; }
  return game;
}
bool monitorGameRunning = false;
pthread_t pthreadMonitor;
extern "C" void notify(bool show_watermark, const char *text, ...);


//
// This function is used to fix the mc4 decrypted xml file
//
void replaceAllOccurrences(std::string &source,
                           const std::vector<std::string> &targets,
                           const std::vector<std::string> &replacements) {
  for (size_t i = 0; i < targets.size(); ++i) {
    size_t pos = 0;
    while ((pos = source.find(targets[i], pos)) != std::string::npos) {
      source.replace(pos, targets[i].length(), replacements[i]);
      pos += replacements[i].length(); // Move past the replacement
    }
  }
}

void *CheatManager::MonitorOpenGame(CheatMetadata *cheatMeta) {

  while (monitorGameRunning) {
    if (sceSystemServiceGetAppIdOfRunningBigApp() < 0) {
      break;
    }

    sleep(1);
  }

  auto cleanParsed = [&](std::unordered_map<std::string, CheatParsed> &x) {
    for (auto &pair : x) {
      if (pair.second.parsed) {
        pair.second.parsed = nullptr;
      }
    }
  };

  if (currentGameCheat != nullptr) {
    delete currentGameCheat;
    currentGameCheat = nullptr;
  }
  //
  // Clean the parsed and the current cheat pointers
  //
  cleanParsed(cheatMeta->json);
  cleanParsed(cheatMeta->mc4);
  cleanParsed(cheatMeta->shn);

  monitorGameRunning = false;

  return nullptr;
}
bool ParseTXTEntry(char *line, char *title_id, char *version, char *game_name,
                   char *filename) {
  //
  // Example line => CUSA05786_01.04_kingdom1.elf.json=KINGDOM HEARTS -
  // HD 1.5+2.5 ReMIX -
  //

  // Initialize title_id and version to empty strings for safe logging
  title_id[0] = '\0';
  version[0] = '\0';

  if (strlen(line) < 20) {
    //
    // 20 bytes is the mininum that a entry can have
    //
    etaHEN_log("ParseTXTEntry: %s %s Invalid line length (%zu), skipping...",
              title_id, version, strlen(line));
    return false;
  }

  int n = sscanf(line, "%255[^=]=%511[^\n]", filename, game_name);

  if (n != 2) {
    //
    // If no expected matches
    //
    etaHEN_log("ParseTXTEntry: sscanf Invalid line format: '%s', skipping...",
               line);
    return false;
  }

  // Look for any of the separators: '_', '-', or space
  char *version_start = NULL;
  char *underscore_sep = strchr(filename, '_');
  char *dash_sep = strchr(filename, '-');
  char *space_sep = strchr(filename, ' ');

  // Find which separator comes first (if any)
  if (underscore_sep != NULL) {
    version_start = underscore_sep;
  }

  if (dash_sep != NULL && (version_start == NULL || dash_sep < version_start)) {
    version_start = dash_sep;
  }

  if (space_sep != NULL &&
      (version_start == NULL || space_sep < version_start)) {
    version_start = space_sep;
  }

  // If no separator found, return false
  if (version_start == NULL) {
    etaHEN_log(
        "ParseTXTEntry: No separator found in filename '%s', skipping...",
        filename);
    return false;
  }

  // Copy the title ID
  size_t title_id_len = version_start - filename;
  if (title_id_len > 0 && title_id_len < MAX_CHEAT_TITLE_ID_LEN) {
    strncpy(title_id, filename, title_id_len);
    title_id[title_id_len] = '\0';
  } else {
    etaHEN_log("ParseTXTEntry: Invalid title ID length in '%s', skipping...",
               filename);
    return false;
  }

  version_start++; // Skip the separator

  // kadorna1: the source suffix begins at the first underscore after the
  // version. Treating ".mc4" as a PS5 version segment broke PS4 MC4 imports.
  char *underscore_start = strchr(version_start, '_');
  char *extension_start = strrchr(version_start, '.');
  char *version_end = underscore_start ? underscore_start : extension_start;
  if (!version_end || !memchr(version_start, '.', version_end - version_start)) {
    etaHEN_log("TitleID %s: Invalid version in '%s', skipping...",
               title_id, filename);
    return false;
  }
  size_t version_len = version_end - version_start;

  // Copy the version string
  if (version_len < MAX_CHEAT_VERSION_LEN) {
    strncpy(version, version_start, version_len);
    version[version_len] = '\0';
  } else {
    etaHEN_log("TitleID %s: Version string too long, truncating", title_id);
    strncpy(version, version_start, MAX_CHEAT_VERSION_LEN - 1);
    version[MAX_CHEAT_VERSION_LEN - 1] = '\0';
  }

 // etaHEN_log("TitleID %s Version %s: Successfully parsed entry for '%s'",
  //           title_id, version, game_name);
  return true;
}

void ParseFile(CheatExtType extensionType) {
  CheatMetadata jsonMetadata;
  char cheat_file_path[MAX_CHEAT_FILEPATH_LEN];
  char filename[MAX_CHEAT_NAME];
  char title_id[MAX_CHEAT_TITLE_ID_LEN];
  char version[MAX_CHEAT_VERSION_LEN];
  char game_name[MAX_CHEAT_GAMENAME_LEN];
  std::string file_extension, path;

  if (extensionType == JSON_CHEAT) {
    file_extension = "json";
    path = JSON_CHEATS_LIST;
  } else if (extensionType == MC4_CHEAT) {
    file_extension = "mc4";
    path = MC4_CHEATS_LIST;
  } else if (extensionType == SHN_CHEAT) {
    file_extension = "shn";
    path = SHN_CHEATS_LIST;
  } else {
    etaHEN_log("Invalid cheat filetype!");
    return;
  }

  std::ifstream stream(path);
  if (stream.is_open()) {
    int line_num = 0;
    for (std::string line; std::getline(stream, line);) {
      line_num++;
      bzero(cheat_file_path, MAX_CHEAT_FILEPATH_LEN);
      bzero(title_id, MAX_CHEAT_TITLE_ID_LEN);
      bzero(version, MAX_CHEAT_VERSION_LEN);
      bzero(game_name, MAX_CHEAT_GAMENAME_LEN);
      bzero(filename, MAX_CHEAT_NAME);

      // etaHEN_log("Parsing line %d", line_num);

      if (!ParseTXTEntry((char *)line.c_str(), title_id, version, game_name,
                         filename)) {
        etaHEN_log("Invalid json line %d, skipping...", line_num);
        continue;
      }

      if (!strlen(title_id) || !strlen(version) || !strlen(game_name) ||
          !strlen(filename)) {
        etaHEN_log("Invalid json line %d, skipping, wrong entry values!...",
                   line_num);
        continue;
      }

      snprintf(cheat_file_path, MAX_CHEAT_FILEPATH_LEN, "%s/%s/%s",
               CHEATS_DIRECTORY, file_extension.c_str(), filename);

      // etaHEN_log("Cheat file path: %s", cheat_file_path);
      // etaHEN_log("Title ID: %s %s", title_id, version);

      std::string tid = std::string(title_id);
      std::string game_name_str = std::string(game_name);
      std::string version_str = std::string(version);
      std::string cheat_file_path_str = std::string(cheat_file_path);

      //
      // Remove the .xml from mc4 cheat files
      //
      if (cheat_file_path_str.rfind(".mc4.xml") != std::string::npos) {
        cheat_file_path_str.resize(cheat_file_path_str.size() - 4);
      }
      struct stat cheat_stat;
      if (stat(cheat_file_path_str.c_str(), &cheat_stat) != 0 ||
          !S_ISREG(cheat_stat.st_mode))
        continue;

      auto it = cache.find(tid);
      CheatParsed parsedCheat;
      parsedCheat.parsed = nullptr;

      parsedCheat.filepaths.push_back(cheat_file_path_str);

      if (it != cache.end()) {
        CheatMetadata *meta = &it->second;
        std::unordered_map<std::string, CheatParsed>::iterator version_it;
        std::unordered_map<std::string, CheatParsed> *extension;

        switch (extensionType) {
        case JSON_CHEAT:
          version_it = meta->json.find(version_str);
          extension = &meta->json;
          break;
        case MC4_CHEAT:
          version_it = meta->mc4.find(version_str);
          extension = &meta->mc4;
          break;
        case SHN_CHEAT:
          version_it = meta->shn.find(version_str);
          extension = &meta->shn;
          break;
        default:
          etaHEN_log("Invalid cheat extension type!");
          return;
        }

        if (version_it == extension->end()) {
          //
          // Insert new cheat for a different version;
          //
          // etaHEN_log("New cheat version for %s\n",
          // cheat_file_path_str.c_str());
          extension->insert(std::make_pair(version_str, parsedCheat));
        } else {
          // etaHEN_log("New etahen cheatfile for %s version %s\n",
          // cheat_file_path_str.c_str(), version);
          std::string &selected = version_it->second.filepaths.front();
          if (newer_cheat(cheat_file_path_str, selected))
            selected = cheat_file_path_str;
        }

        continue;
      }
      //
      // New cache entry
      //
      CheatMetadata meta;
      meta.title_id = tid;
      meta.game_name = game_name_str;

      switch (extensionType) {
      case JSON_CHEAT:
        meta.json.insert(std::make_pair(version_str, parsedCheat));
        break;
      case MC4_CHEAT:
        meta.mc4.insert(std::make_pair(version_str, parsedCheat));
        break;
      case SHN_CHEAT:
        meta.shn.insert(std::make_pair(version_str, parsedCheat));
        break;
      default:
        etaHEN_log("Invalid cheat extension type!");
        return;
      }

      cache.insert(std::make_pair(tid, meta));
    }
  }

  // etaHEN_log("Finished processing %s", path.c_str());
}

//
// Parse the json.txt, m4.txt and shn.txt file to build the lookup table
//
void *MakeInitialCheatCache(void *) {
  cache.clear();
  load_cheat_submissions();
  ParseFile(JSON_CHEAT);
  ParseFile(MC4_CHEAT);
  ParseFile(SHN_CHEAT);
  if (!xml_index_ready) rebuild_xml_index();

  return NULL;
}

//
// Search the cheat file file inside the cheat directory
//
GameCheat *CheatManager::GetGameCheat(const std::string &name,
                                      const std::string &version) {
  if (cache.empty())
    MakeInitialCheatCache(NULL);

  auto it = cache.find(name);

  if (it == cache.end()) {
    // XML patches can exist for a title without a JSON/MC4/SHN cheat index.
    it = cache.emplace(name, CheatMetadata{}).first;
    it->second.title_id = name;
  }

  CheatMetadata *meta = &it->second;
  GameCheat *cheat = nullptr;
  // GameCheat* tmp = nullptr;

  if (meta->json.size()) {
    cheat = LoadCheat(meta, version, JSON_CHEAT, cheat);
    // if (tmp) cheat = tmp;
  }

  if (meta->mc4.size()) {
    cheat = LoadCheat(meta, version, MC4_CHEAT, cheat);
    // if (tmp) cheat = tmp;
  }

  if (meta->shn.size()) {
    cheat = LoadCheat(meta, version, SHN_CHEAT, cheat);
    // if (tmp) cheat = tmp;
  }

  cheat = load_external_xml(name, version, cheat);

  if (cheat) {
    cheat->titleId = name;
    if (currentGameCheat != nullptr && currentGameCheat != cheat) {
      //
      // The game has changed, update the gameCheat attributes
      //
      for (auto &cheat : currentGameCheat->cheats) {
        cheat.enabled = false; // Set enabled to false for each cheat
      }
    }

    if (!currentGameCheat) {
      //
      // Launch the monitor thread
      //
      if (monitorGameRunning) {
        monitorGameRunning = false;
        void *ret;
        pthread_join(pthreadMonitor, &ret);
      }

      //etaHEN_log("Starting monitor thread...");
      monitorGameRunning = true;
      pthread_create(&pthreadMonitor, NULL, (void *(*)(void *))MonitorOpenGame,
                     meta);
      pthread_detach(pthreadMonitor);
    }

    etaHEN_log("Loaded cheat for %s", cheat->name.c_str());
  }

  currentGameCheat = cheat;

  return cheat;
}

//
// Search on the local folder the current game
//
GameCheat *CheatManager::LoadCheat(CheatMetadata *meta,
                                   const std::string &version,
                                   CheatExtType type, GameCheat *cheat) {
  GameCheat *gameCheats = nullptr;

  if (cheat) {
    gameCheats = cheat;
  }
  //
  // Starting loading cheats
  //
  std::unordered_map<std::string, CheatParsed>::iterator it;
  std::unordered_map<std::string, CheatParsed> *extIterator;

  switch (type) {
  case JSON_CHEAT:
    it = meta->json.find(version);
    extIterator = &meta->json;
    break;
  case MC4_CHEAT:
    it = meta->mc4.find(version);
    extIterator = &meta->mc4;
    break;
  case SHN_CHEAT:
    it = meta->shn.find(version);
    extIterator = &meta->shn;
    break;
  }

  if (it != extIterator->end()) {
    if (it->second.parsed) {
      gameCheats = it->second.parsed;
    } else {
      // Load json cheats
      // Version -> VersionPath
      CheatParsed *cheatParsed = &it->second;
      if (cheatParsed->filepaths.size() == 1) {
        //
        // Best case scenario
        //
        switch (type) {
        case JSON_CHEAT:
          gameCheats = CheatManagerFormats::ParseJSONCheat(
              cheatParsed->filepaths[0], gameCheats);
          break;
        case MC4_CHEAT:
          gameCheats = CheatManagerFormats::ParseMC4Cheat(
              cheatParsed->filepaths[0], gameCheats);
          break;
        case SHN_CHEAT:
          gameCheats = CheatManagerFormats::ParseSHNCheat(
              cheatParsed->filepaths[0], gameCheats);
          break;
        }

      } else {
        GameCheat *(*Parse)(const std::string &, GameCheat *);
        switch (type) {
        case JSON_CHEAT:
          Parse = CheatManagerFormats::ParseJSONCheat;
          break;
        case MC4_CHEAT:
          Parse = CheatManagerFormats::ParseMC4Cheat;
          break;
        case SHN_CHEAT:
          Parse = CheatManagerFormats::ParseSHNCheat;
          break;
        }

        //
        // Parse all json and concat it IF is from the SAME process
        //
        for (const auto &filepath : cheatParsed->filepaths) {
          gameCheats = Parse(filepath, gameCheats);
        }
      }

      cheatParsed->parsed = gameCheats;
    }
  }

  return gameCheats;
}

typedef struct
{
    uint64_t pad0;
    char version_str[0x1C];
    uint32_t version;
    uint64_t pad1;
} OrbisKernelSwVersion;

extern "C" {
    int sceKernelGetProsperoSystemSwVersion(OrbisKernelSwVersion *version);
}

//
// Enable/Disable cheat based on the current cheat state
//
// kadorna1: all cheat formats use one checked backend. The DMAP transport is
// from OnionHEN's libonion_proc; ptrace PT_IO fails on some 13.60 game pages.
static int read_cheat_memory(int pid, int fw, uint64_t addr, void *dst,
                             size_t len) {
  return fw >= 0x840 ? onion_proc_copyout(pid, addr, dst, len)
                     : mdbg_copyout(pid, addr, dst, len);
}
static int write_cheat_memory(int pid, int fw, uint64_t addr, const void *src,
                              size_t len, int section_prot) {
  if (fw < 0x840) return mdbg_copyin(pid, src, addr, len);
  if (section_prot < 0) return pt_copyin(pid, src, addr, len);
  if ((section_prot & PROT_EXEC) == 0)
    return onion_proc_copyin(pid, addr, src, len);

  // An executable image can be mapped copy-on-write. A DMAP write updates
  // the physical backing page without taking the process VM write path.
  // Use ptrace for code, and reject the line if that virtual write fails.
  if (addr > UINT64_MAX - len - (PS5_PAGE_SIZE - 1)) return -1;
  const uint64_t page = ROUND_PG_DOWN(addr);
  const uint64_t span = ROUND_PG(addr + len) - page;
  if (!span || span > 0x20000) return -1;
  const int protect_rc = kernel_mprotect(pid, page, span,
                                         section_prot | PROT_WRITE);
  if (protect_rc != 0) {
    etaHEN_log("Executable cheat mprotect failed pid=%d addr=0x%llx rc=%d errno=%d",
               pid, (unsigned long long)page, protect_rc, errno);
    return -1;
  }
  const int rc = pt_copyin(pid, src, addr, len);
  const int write_errno = errno;
  const int restore_rc = kernel_mprotect(pid, page, span, section_prot);
  if (rc != 0 || restore_rc != 0)
    etaHEN_log("Executable cheat VM write failed pid=%d addr=0x%llx pt=%d errno=%d restore=%d",
               pid, (unsigned long long)addr, rc, write_errno, restore_rc);
  return rc == 0 && restore_rc == 0 ? 0 : -1;
}

static int module_section_prot(const module_info_t &module, uint64_t addr,
                               size_t len) {
  for (const auto &section : module.sections) {
    if (section.vaddr && section.size && addr >= section.vaddr &&
        addr - section.vaddr <= section.size &&
        len <= section.size - (addr - section.vaddr))
      return static_cast<int>(section.prot);
  }
  return -1;
}
static bool zero_bytes(const ByteArray &bytes) {
  return !bytes.empty() &&
         std::all_of(bytes.begin(), bytes.end(),
                     [](uint8_t b) { return b == 0; });
}

// Search only reported module sections. An ambiguous or unreadable pattern is
// rejected; a guessed match can redirect execution into unrelated code.
static bool scan_module_pattern(int pid, int fw, const module_info_t &module,
                                const ByteArray &pattern,
                                const ByteArray &wildcard, uint64_t &match) {
  if (pattern.empty() || pattern.size() != wildcard.size()) return false;
  bool found = false;
  ByteArray bytes(0x4000 + pattern.size() - 1);
  for (int s = 0; s < MODULE_INFO_MAX_SECTIONS; ++s) {
    const auto &sec = module.sections[s];
    if (!sec.vaddr || sec.size < pattern.size() || sec.size > 0x40000000)
      continue;
    for (uint64_t off = 0; off + pattern.size() <= sec.size; off += 0x4000) {
      size_t len = std::min<uint64_t>(bytes.size(), sec.size - off);
      if (read_cheat_memory(pid, fw, sec.vaddr + off, bytes.data(), len))
        return false;
      for (size_t i = 0; i + pattern.size() <= len && i < 0x4000; ++i) {
        bool same = true;
        for (size_t j = 0; j < pattern.size(); ++j)
          if (!wildcard[j] && bytes[i+j] != pattern[j]) { same = false; break; }
        if (same) {
          if (found) return false;
          match = sec.vaddr + off + i;
          found = true;
        }
      }
    }
  }
  return found;
}

static bool rel32_jump(uint64_t from, uint64_t to, ByteArray &out) {
  if (from > INT64_MAX || to > INT64_MAX ||
      from > INT64_MAX - 5) return false;
  int64_t distance = static_cast<int64_t>(to) -
                     static_cast<int64_t>(from + 5);
  if (distance < INT32_MIN || distance > INT32_MAX) return false;
  out.resize(5); out[0] = 0xe9;
  uint32_t rel = static_cast<uint32_t>(distance);
  for (int i = 0; i < 4; ++i) out[i+1] = rel >> (i*8);
  return true;
}

bool CheatManager::ToggleCheat(int pid, const std::string &title_id,
                               int cheat_index, std::string &cheat_name) {
  if (!currentGameCheat || pid <= 1 || cheat_index < 0 ||
      currentGameCheat->titleId != title_id ||
      static_cast<size_t>(cheat_index) >= currentGameCheat->cheats.size()) {
    etaHEN_log("Rejected invalid cheat index %d for %s", cheat_index,
               title_id.c_str());
    return false;
  }

  OrbisKernelSwVersion sys_ver{};
  if (sceKernelGetProsperoSystemSwVersion(&sys_ver) != 0)
    return false;
  const int fw = sys_ver.version >> 16;
  CheatInfo &cheat = currentGameCheat->cheats[cheat_index];
  cheat_name = cheat.name;
  module_info_t *target_mod = get_module_handle(pid, cheat.module_name.c_str());
  if (!target_mod) {
    etaHEN_log("Cheat target module %s not loaded in pid %d",
               cheat.module_name.c_str(), pid);
    return false;
  }
  module_info_t *ps2_lib = get_module_handle(pid, "libScePs2EmuMenuDialog.sprx");
  const bool is_ps2 = ps2_lib != nullptr;
  free(ps2_lib);

  etaHEN_log("Cheat target %s pid=%d fw=0x%x base=0x%llx size=0x%x",
             cheat.module_name.c_str(), pid, fw,
             (unsigned long long)target_mod->sections[0].vaddr,
             target_mod->sections[0].size);

  if (pt_attach_proc(pid) < 0) {
    etaHEN_log("Cannot attach to cheat target pid %d", pid);
    free(target_mod);
    return false;
  }

  bool ok = true;
  const bool enabling = !cheat.enabled;
  Mods resolved = enabling ? cheat.mods : cheat.appliedMods;
  if (resolved.empty()) {
    etaHEN_log("No resolved memory lines for cheat %s", cheat.name.c_str());
    ok = false;
  }

  if (ok && enabling) {
    Mods expanded;
    for (const CheatMemory &src : resolved) {
      if (src.addressKind == CheatMemory::DIRECT) {
        expanded.push_back(src); continue;
      }
      uint64_t match = 0;
      if (!scan_module_pattern(pid, fw, *target_mod, src.pattern,
                               src.wildcard, match) ||
          (src.patternOffset < 0 &&
           match < static_cast<uint64_t>(-src.patternOffset)) ||
          (src.patternOffset > 0 &&
           match > UINT64_MAX - static_cast<uint64_t>(src.patternOffset))) {
        etaHEN_log("Pattern absent, ambiguous, or unreadable for %s",
                   cheat.name.c_str()); ok = false; break;
      }
      uint64_t hook = match + src.patternOffset;
      if (src.addressKind == CheatMemory::MASK) {
        CheatMemory direct = src;
        direct.addressKind = CheatMemory::DIRECT;
        direct.absolute = true; direct.Offset = hook;
        expanded.push_back(std::move(direct));
      } else {
        uint64_t cave = 0;
        if (!scan_module_pattern(pid, fw, *target_mod, src.targetPattern,
                                 src.targetWildcard, cave) ||
            cave > UINT64_MAX - src.On.size() - 5 ||
            hook > UINT64_MAX - src.jumpSize) {
          etaHEN_log("Detour target absent/ambiguous for %s",
                     cheat.name.c_str()); ok = false; break;
        }
        ByteArray back, in;
        if (!rel32_jump(cave + src.On.size(), hook + src.jumpSize, back) ||
            !rel32_jump(hook, cave, in)) { ok = false; break; }
        in.resize(src.jumpSize, 0x90);
        auto direct = [&](uint64_t address, ByteArray value) {
          CheatMemory mod{};
          mod.absolute = true; mod.Offset = address;
          mod.On = std::move(value); mod.restoreOriginal = true;
          expanded.push_back(std::move(mod));
        };
        direct(cave, src.On);
        direct(cave + src.On.size(), std::move(back));
        direct(hook, std::move(in));
      }
    }
    if (ok) resolved = std::move(expanded);
  }

  // The stock Master Code convention stores an OFF-byte reference in an MC
  // line. Resolve it only against the enabled master code; never guess an
  // address when the byte pattern is absent.
  if (ok && enabling && currentGameCheat->masterCodeId < 0 &&
      (cheat.name.find("Master Code") != std::string::npos ||
       cheat.name.find("Mastercode") != std::string::npos)) {
    currentGameCheat->masterCodeId = cheat_index;
  } else if (ok && enabling && currentGameCheat->masterCodeId >= 0 &&
             cheat.name.rfind("MC", 0) == 0 && resolved.size() == 1 &&
             resolved[0].section != 0) {
    const int master_id = currentGameCheat->masterCodeId;
    if (static_cast<size_t>(master_id) >= currentGameCheat->cheats.size() ||
        !currentGameCheat->cheats[master_id].enabled ||
        currentGameCheat->cheats[master_id].mods.empty()) {
      etaHEN_log("MC cheat %s requires its enabled Master Code",
                 cheat.name.c_str());
      ok = false;
    } else {
      const CheatMemory &master = currentGameCheat->cheats[master_id].mods[0];
      if (master.section < 0 || master.section >= MODULE_INFO_MAX_SECTIONS) {
        ok = false;
      }
      const uint64_t base = ok ? target_mod->sections[master.section].vaddr : 0;
      const uint64_t master_addr = master.absolute ? master.Offset
                                                   : base + master.Offset;
      ByteArray live(master.On.size());
      if (!ok || !master_addr || live.empty() ||
          read_cheat_memory(pid, fw, master_addr,
                                           live.data(), live.size()) != 0) {
        etaHEN_log("Could not read Master Code at 0x%llx",
                   (unsigned long long)master_addr);
        ok = false;
      } else {
        auto match = std::search(live.begin(), live.end(),
                                 resolved[0].Off.begin(),
                                 resolved[0].Off.end());
        if (resolved[0].Off.empty() || match == live.end()) {
          etaHEN_log("MC reference not found in Master Code; refusing guess");
          ok = false;
        } else {
          resolved[0].Offset = master.Offset +
              static_cast<uint64_t>(std::distance(live.begin(), match));
          resolved[0].section = master.section;
        }
      }
    }
  }

  struct PlannedWrite {
    CheatMemory *mod;
    uint64_t addr;
    ByteArray before;
    int section_prot = -1;
    bool needs_cave = false;
    bool touched = false;
    uint64_t cave_page = 0;
    size_t cave_span = 0;
  };
  std::vector<PlannedWrite> plan;
  plan.reserve(resolved.size());

  for (CheatMemory &mod : resolved) {
    if (!ok) break;
    if (mod.addressKind != CheatMemory::DIRECT || mod.On.empty() ||
        mod.On.size() > 0x10000 ||
        (!mod.restoreOriginal && mod.Off.size() != mod.On.size()) ||
        mod.section < 0 || mod.section >= MODULE_INFO_MAX_SECTIONS) {
      etaHEN_log("Invalid cheat line in %s", cheat.name.c_str());
      ok = false;
      break;
    }
    const uint64_t section_base = target_mod->sections[mod.section].vaddr;
    if (!mod.absolute && !section_base) {
      etaHEN_log("Missing module section %d for %s", mod.section,
                 cheat.name.c_str());
      ok = false;
      break;
    }
    if (!mod.absolute &&
        mod.Offset > std::numeric_limits<uint64_t>::max() - section_base) {
      ok = false;
      break;
    }
    const uint64_t addr = (is_ps2 || mod.absolute)
                              ? mod.Offset : section_base + mod.Offset;
    if (!addr || addr > std::numeric_limits<uint64_t>::max() - mod.On.size()) {
      ok = false;
      break;
    }
    const int section_prot = module_section_prot(*target_mod, addr,
                                                mod.On.size());
    for (const PlannedWrite &other : plan) {
      if (addr < other.addr + other.mod->On.size() &&
          other.addr < addr + mod.On.size()) {
        etaHEN_log("Overlapping cheat lines in %s", cheat.name.c_str());
        ok = false;
        break;
      }
    }
    if (!ok) break;
    PlannedWrite item{&mod, addr, ByteArray(mod.On.size()), section_prot};
    const int read_rc = read_cheat_memory(pid, fw, addr,
                                          item.before.data(),
                                          item.before.size());
    if (read_rc != 0) {
      if (enabling && !mod.restoreOriginal &&
          !mod.codeCaveReloc && zero_bytes(mod.Off)) {
        item.needs_cave = true;
      } else {
        etaHEN_log("Cheat target unreadable addr=0x%llx len=%zu rc=%d; "
                   "no code cave for nonzero OFF bytes",
                   (unsigned long long)addr, mod.On.size(), read_rc);
        ok = false;
        break;
      }
    } else if (enabling && !mod.restoreOriginal &&
               item.before != mod.Off) {
      etaHEN_log("Original bytes differ for %s at 0x%llx; refusing patch",
                 cheat.name.c_str(), (unsigned long long)addr);
      ok = false;
      break;
    } else if (!enabling && item.before != mod.On) {
      etaHEN_log("Live bytes changed for %s at 0x%llx; refusing restore",
                 cheat.name.c_str(), (unsigned long long)addr);
      ok = false;
      break;
    }
    if (section_prot < 0 && !mod.absolute) {
      const bool cave = item.needs_cave || mod.codeCaveReloc ||
                        (enabling && zero_bytes(mod.Off));
      if (!cave) {
        etaHEN_log("Cheat %s addr=0x%llx is outside %s module sections",
                   cheat.name.c_str(), (unsigned long long)addr,
                   cheat.module_name.c_str());
        ok = false;
        break;
      }
      item.section_prot = PROT_READ | PROT_WRITE | PROT_EXEC;
    }
    etaHEN_log("Cheat %s addr=0x%llx prot=0x%x backend=%s",
               cheat.name.c_str(), (unsigned long long)addr,
               item.section_prot,
               fw < 0x840 ? "mdbg" :
               item.section_prot < 0 || item.section_prot & PROT_EXEC
                   ? "ptrace" : "DMAP");
    plan.push_back(std::move(item));
  }

  // Map only an explicitly zero-filled code cave after all ordinary lines
  // have passed preflight. A failed direct write must never create a page.
  std::vector<std::pair<uint64_t, size_t>> created_caves;
  for (PlannedWrite &item : plan) {
    if (!ok || !item.needs_cave) break;
    const uint64_t end = item.addr + item.mod->On.size();
    if (end > std::numeric_limits<uint64_t>::max() - (PS5_PAGE_SIZE - 1)) {
      ok = false; break;
    }
    item.cave_page = ROUND_PG_DOWN(item.addr);
    item.cave_span = ROUND_PG(end) - item.cave_page;
    if (item.cave_span == 0 || item.cave_span > 0x10000) {
      ok = false; break;
    }
    if (read_cheat_memory(pid, fw, item.addr, item.before.data(),
                          item.before.size()) != 0) {
      intptr_t mapped = pt_mmap(pid, item.cave_page, item.cave_span,
                                PROT_READ | PROT_WRITE,
                                MAP_PRIVATE | MAP_ANON, -1, 0);
      if (static_cast<uint64_t>(mapped) != item.cave_page) {
        etaHEN_log("Code cave map failed at 0x%llx, returned 0x%llx",
                   (unsigned long long)item.cave_page,
                   (unsigned long long)mapped);
        if (mapped > 0) (void)pt_munmap(pid, mapped, item.cave_span);
        ok = false; break;
      }
      created_caves.emplace_back(item.cave_page, item.cave_span);
    }
    if (kernel_mprotect(pid, item.cave_page, item.cave_span,
                        PROT_READ | PROT_WRITE | PROT_EXEC) != 0 ||
        read_cheat_memory(pid, fw, item.addr, item.before.data(),
                          item.before.size()) != 0 ||
        !zero_bytes(item.before)) {
      etaHEN_log("Code cave was not blank/readable at 0x%llx",
                 (unsigned long long)item.addr);
      ok = false; break;
    }
  }

  if (ok) {
    for (PlannedWrite &item : plan) {
      const ByteArray &wanted = enabling ? item.mod->On : item.mod->Off;
      if (enabling && item.mod->restoreOriginal)
        item.mod->Off = item.before;
      item.touched = true;
      ByteArray verify(wanted.size());
      const int wr = write_cheat_memory(pid, fw, item.addr,
                                        wanted.data(), wanted.size(),
                                        item.section_prot);
      const int rd = wr == 0
          ? read_cheat_memory(pid, fw, item.addr, verify.data(), verify.size())
          : -1;
      if (wr != 0 || rd != 0 || verify != wanted) {
        etaHEN_log("Cheat write/verify failed %s addr=0x%llx wr=%d rd=%d",
                   cheat.name.c_str(), (unsigned long long)item.addr, wr, rd);
        ok = false;
        break;
      }
      if (item.needs_cave) item.mod->codeCaveReloc = true;
    }
  }

  if (!ok) {
    for (auto it = plan.rbegin(); it != plan.rend(); ++it) {
      if (it->touched &&
          write_cheat_memory(pid, fw, it->addr, it->before.data(),
                             it->before.size(), it->section_prot) != 0)
        etaHEN_log("Cheat rollback failed at 0x%llx",
                   (unsigned long long)it->addr);
    }
    for (auto it = created_caves.rbegin(); it != created_caves.rend(); ++it)
      (void)pt_munmap(pid, it->first, it->second);
  }

  const int detach_rc = pt_detach_proc(pid, 0);
  if (detach_rc != 0) {
    etaHEN_log("Cheat target detach failed pid=%d errno=%d", pid, errno);
    ok = false;
  }
  if (ok) {
    cheat.enabled = enabling;
    if (enabling) cheat.appliedMods = std::move(resolved);
    else cheat.appliedMods.clear();
  }
  free(target_mod);
  etaHEN_log("Cheat %s %s: %s", cheat.name.c_str(),
             enabling ? "enable" : "disable", ok ? "verified" : "rejected");
  return ok;
}

GameCheat *
CheatManager::CheatManagerFormats::ParseJSONCheat(const std::string &filename,
                                                  GameCheat *parsed) {

  struct stat st;
  GameCheat *cheat = parsed;
  if (stat(filename.c_str(), &st) != 0) {
    etaHEN_log("CheatManager: %s does not exist!", filename.c_str());
    return cheat;
  }

  int cheat_fd = open(filename.c_str(), O_RDONLY);

  if (cheat_fd < 0) {
    etaHEN_log("CheatManager: Unable to open %s!", filename.c_str());
    return cheat;
  }

  if (st.st_size <= 0 || st.st_size > 2 * 1024 * 1024) {
    close(cheat_fd);
    return cheat;
  }
  char *cheat_data = (char *)calloc(st.st_size + 1, sizeof(char));
  if (!cheat_data) { close(cheat_fd); return cheat; }

  if (read(cheat_fd, cheat_data, st.st_size) != st.st_size) {
    close(cheat_fd);
    free(cheat_data);
    etaHEN_log("CheatManager: Unable to read file %s", filename.c_str());
    return cheat;
  }

  close(cheat_fd);
  //
  // Parse json
  //
  nlohmann::json cheat_json;

  try {
    cheat_json = nlohmann::json::parse(cheat_data);
  } catch (const std::exception &e) {
    etaHEN_log("CheatManager: Failed to parse json: %s", e.what());
    free(cheat_data);
    return cheat;
  }

  std::string process_target;
  std::string name;

  if (cheat_json.contains("process") && cheat_json["process"].is_string() &&
      cheat_json.contains("name") && cheat_json["name"].is_string()) {
    process_target = cheat_json["process"];
    name = cheat_json["name"];
  } else {
    goto error;
  }

  //
  // Cheat metadata
  //
  if (!cheat) {
    cheat = new GameCheat;
    cheat->name = name;
    cheat->masterCodeId = -1;
  }

  if (cheat_json.contains("mods") && cheat_json["mods"].is_array()) {
    auto mods = cheat_json["mods"];

    for (auto &mod : mods) {
      if (mod.is_object()) {
        CheatInfo mod_info;

        if (mod.contains("name") && mod["name"].is_string()) {
          mod_info.name = mod["name"].get<std::string>();
        } else {
          continue;
        }

        if (mod.contains("description") && mod["description"].is_string()) {
          mod_info.description = mod["description"].get<std::string>();
        }

        mod_info.enabled = false;
        mod_info.module_name = process_target;

        //
        // Parse memory patches
        //
        if (mod.contains("memory") && mod["memory"].is_array()) {
          auto memory_json = mod["memory"];

          for (auto &memory : memory_json) {
            if (memory.is_object()) {

              std::string offset;
              std::string on;
              std::string off;
              std::string section;

              if (memory.contains("offset") && memory["offset"].is_string()) {
                offset = memory["offset"];
              }
              if (memory.contains("on") && memory["on"].is_string()) {
                on = memory["on"];
              }
              if (memory.contains("off") && memory["off"].is_string()) {
                off = memory["off"];
              }
              if (memory.contains("section") &&
                  (memory["section"].is_string() ||
                   memory["section"].is_number_integer())) {
                section = memory["section"].is_string()
                    ? memory["section"].get<std::string>()
                    : memory["section"].dump();
              }

              if (on.size() && off.size() && offset.size()) {
                CheatMemory mem{};
                if (!parse_hex_address(offset, mem.Offset) ||
                    !parse_hex_bytes(on, mem.On) ||
                    !parse_hex_bytes(off, mem.Off) ||
                    mem.On.size() != mem.Off.size()) {
                  etaHEN_log("Skipping invalid JSON cheat line in %s",
                             filename.c_str());
                  continue;
                }

                if (section.size()) {
                  char *end = nullptr;
                  long section_num = strtol(section.c_str(), &end, 10);
                  if (end == section.c_str() || *end || section_num < 0 ||
                      section_num >= MODULE_INFO_MAX_SECTIONS)
                    continue;
                  mem.section = static_cast<int>(section_num);
                }
                mod_info.mods.push_back(mem);
              }
            }
          }
        }
        if (!mod_info.mods.empty()) cheat->cheats.push_back(mod_info);
      }
    }
  }

  //
  // Parse authors
  //
  if (cheat_json.contains("credits") && cheat_json["credits"].is_array()) {
    auto authors = cheat_json["credits"];

    for (auto &author : authors) {
      if (author.is_string()) {
        cheat->authors.push_back(author.get<std::string>());
      }
    }
  }

  goto success;

error:
  etaHEN_log("CheatManager: Invalid cheat file %s", filename.c_str());

success:
  free(cheat_data);
  return cheat;
}

GameCheat *
CheatManager::CheatManagerFormats::ParseMC4Cheat(const std::string &filename,
                                                 GameCheat *parsed) {
  GameCheat *cheat = parsed;
  struct stat st;
  etaHEN_log("Loading MC4 script %s!", filename.c_str());

  if (stat(filename.c_str(), &st) != 0) {
    etaHEN_log("CheatManager::ParseMC4Cheat: %s does not exist!",
               filename.c_str());
    return cheat;
  }

  int cheat_fd = open(filename.c_str(), O_RDONLY);

  if (cheat_fd < 0) {
    etaHEN_log("CheatManager::ParseMC4Cheat: Unable to open %s!",
               filename.c_str());
    return cheat;
  }

  if (st.st_size <= 0 || st.st_size > 2 * 1024 * 1024) {
    close(cheat_fd); return cheat;
  }
  char *cheat_data = (char *)calloc(st.st_size + 1, sizeof(char));
  if (!cheat_data) { close(cheat_fd); return cheat; }

  if (read(cheat_fd, cheat_data, st.st_size) != st.st_size) {
    close(cheat_fd);
    free(cheat_data);
    etaHEN_log("CheatManager::ParseMC4Cheat: Unable to read file %s",
               filename.c_str());
    return cheat;
  }

  close(cheat_fd);

  //
  // Decrypt MC4 data
  //
  size_t decrypted_size = st.st_size;
  uint8_t *decrypted_xml = decrypt_data((uint8_t *)cheat_data, &decrypted_size);
  etaHEN_log("Decrypted at %p size: %d bytes\n", decrypted_xml, decrypted_size);

  if (decrypted_xml) {
    std::string cheat_xml = std::string((char *)decrypted_xml);
    std::vector<std::string> targets = {"&lt;", "&gt;", "\\&quot;"};
    std::vector<std::string> replacement = {"<", ">", "\""};
    replaceAllOccurrences(cheat_xml, targets, replacement);

    //
    // Parse XML
    //
    parsed = CheatManagerFormats::ParseXMLCheat(cheat_xml, parsed);
    if (!parsed) {
      etaHEN_log("Unable to parse cheat file %s!", filename.c_str());
    } else {
      cheat = parsed;
    }
    free(decrypted_xml);
  }

  else {
    etaHEN_log("Unable to decrypt MC4 cheat file %s!", filename.c_str());
  }

  free(cheat_data);
  return cheat;
}

//
// Parse SHN, which is the same as the MC4 but unencrypted
//
GameCheat *
CheatManager::CheatManagerFormats::ParseSHNCheat(const std::string &filename,
                                                 GameCheat *parsed) {
  GameCheat *cheat = parsed;
  struct stat st;
  etaHEN_log("Loading SHN cheat file %s!", filename.c_str());

  if (stat(filename.c_str(), &st) != 0) {
    etaHEN_log("CheatManager::ParseSHNCheat: %s does not exist!",
               filename.c_str());
    return cheat;
  }

  int cheat_fd = open(filename.c_str(), O_RDONLY);

  if (cheat_fd < 0) {
    etaHEN_log("CheatManager::ParseSHNCheat: Unable to open %s!",
               filename.c_str());
    return cheat;
  }

  if (st.st_size <= 0 || st.st_size > 2 * 1024 * 1024) {
    close(cheat_fd); return cheat;
  }
  char *cheat_data = (char *)calloc(st.st_size + 1, sizeof(char));
  if (!cheat_data) { close(cheat_fd); return cheat; }

  if (read(cheat_fd, cheat_data, st.st_size) != st.st_size) {
    close(cheat_fd);
    free(cheat_data);
    etaHEN_log("CheatManager::ParseSHNCheat: Unable to read file %s",
               filename.c_str());
    return cheat;
  }

  close(cheat_fd);

  std::string cheat_xml = std::string((char *)cheat_data);
  cheat = CheatManagerFormats::ParseXMLCheat(cheat_xml, cheat);

  if (!cheat) {
    etaHEN_log("CheatManager::ParseSHNCheat failed to parse SHN file %s!",
               filename.c_str());
  }

  free(cheat_data);

  return cheat;
}

//
// Parse XML cheat file, can be used on both mc4 and shn cheats
//
GameCheat *
CheatManager::CheatManagerFormats::ParseXMLCheat(const std::string &xml,
                                                 GameCheat *parsed) {
  GameCheat *cheat = parsed;
  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_buffer(xml.c_str(), xml.size());

  if (result) {
    pugi::xml_node trainer = doc.child("Trainer");
    if (!trainer) return cheat;
    std::string process_target = trainer.attribute("Process").as_string();
    std::string name = trainer.attribute("Game").as_string();
    std::string author = trainer.attribute("Moder").as_string();
    if (process_target.empty() || name.empty()) return cheat;

    if (!cheat) {
      cheat = new GameCheat;
      cheat->name = name;
      cheat->masterCodeId = -1;
    }

    if (!author.empty()) cheat->authors.push_back(author);
    //
    // Parse mods
    //
    for (pugi::xml_node cheatNode = trainer.child("Cheat"); cheatNode;
         cheatNode = cheatNode.next_sibling("Cheat")) {
      CheatInfo mod_info;
      std::string cheatTitle = cheatNode.attribute("Text").as_string();
      // etaHEN_log("Cheat => %s\n", cheatTitle.c_str());
      mod_info.name = cheatTitle;
      mod_info.description = cheatNode.attribute("Description").as_string();
      mod_info.module_name = process_target;
      mod_info.enabled = false;
      for (pugi::xml_node cheatLine = cheatNode.child("Cheatline"); cheatLine;
           cheatLine = cheatLine.next_sibling("Cheatline")) {
        std::string offset = cheatLine.child("Offset").text().as_string();
        std::string section = cheatLine.child("Section").text().as_string();
        std::string on = cheatLine.child("ValueOn").text().as_string();
        std::string off = cheatLine.child("ValueOff").text().as_string();
        std::string absolute = cheatLine.child("Absolute").text().as_string();  // 09/10/2025 xZenithy
        // etaHEN_log("Offset: %s\nSection: %s\nOn: %s\nOff: %s\n",
        //     offset.c_str(),
        //     section.c_str(),
        //     on.c_str(),
        //     off.c_str()
        // );

        CheatMemory mem{};
        if (!parse_hex_address(offset, mem.Offset) ||
            !parse_hex_bytes(on, mem.On) ||
            !parse_hex_bytes(off, mem.Off) ||
            mem.On.size() != mem.Off.size()) {
          etaHEN_log("Skipping malformed Trainer XML line for %s",
                     cheatTitle.c_str());
          continue;
        }
        if (!section.empty()) {
          char *end = nullptr;
          long section_num = strtol(section.c_str(), &end, 10);
          if (end == section.c_str() || *end || section_num < 0 ||
              section_num >= MODULE_INFO_MAX_SECTIONS)
            continue;
          mem.section = static_cast<int>(section_num);
        }
        std::transform(absolute.begin(), absolute.end(), absolute.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        mem.absolute = absolute == "1" || absolute == "true" ||
                       absolute == "yes";
        mod_info.mods.push_back(std::move(mem));
      }

      if (!mod_info.mods.empty()) cheat->cheats.push_back(std::move(mod_info));
    }
  }

  return cheat;
}

///////// Converters helpers //////////
int CheatManager::Converters::ascii2val(char c) {
  int iRetVal;

  if ((c >= '0') && (c <= '9')) {
    iRetVal = (c - '0');
  } else if ((c >= 'a') && (c <= 'f')) {
    iRetVal = (c - 'a' + 10);
  } else if ((c >= 'A') && (c <= 'F')) {
    iRetVal = (c - 'A' + 10);
  } else {
    iRetVal = 0;
  }

  return iRetVal;
}

ByteArray CheatManager::Converters::unhexlify(std::string &InBuffer) {
  if (InBuffer.size() == 1 || InBuffer.size() % 2) {
    InBuffer.insert(InBuffer.begin(), '0');
  }

  ByteArray OutBuffer(InBuffer.size() / 2);

  for (size_t i = 0, j = 0; i < InBuffer.size(); i += 2, ++j) {
    uint8_t *dest = &OutBuffer[j];
    *dest++ = (((ascii2val(InBuffer[i]) << 4) | (ascii2val(InBuffer[i + 1]))));
  }

  return OutBuffer;
}

// Extract game name from JSON file using the C TinyJSON library
std::string extract_game_name_from_json(const std::string &file_path) {
  std::string game_name = "Unknown Game";

  // Read the file using standard C file operations
  FILE *file = fopen(file_path.c_str(), "r");
  if (!file) {
    etaHEN_log("Failed to open JSON file: %s", file_path.c_str());
    return game_name;
  }

  // Get file size
  fseek(file, 0, SEEK_END);
  long file_size = ftell(file);
  fseek(file, 0, SEEK_SET);

  // Read the entire file
  char *buffer = (char *)malloc(file_size + 1);
  if (!buffer) {
    fclose(file);
    etaHEN_log("Failed to allocate memory for JSON file");
    return game_name;
  }

  size_t bytes_read = fread(buffer, 1, file_size, file);
  buffer[bytes_read] = '\0';
  fclose(file);

// kadorna1: keep TinyJSON's token pool off the small utility IPC thread stack.
#define MAX_JSON_TOKENS 0x1000
  std::vector<json_t> json_mem(MAX_JSON_TOKENS);

  // Parse the JSON
  const json_t *json = json_create(buffer, json_mem.data(), MAX_JSON_TOKENS);
  if (!json) {
    etaHEN_log("JSON parse error for file: %s", file_path.c_str());
    free(buffer);
    return game_name;
  }

  // Find the "name" field
  const json_t *name_field = json_getProperty(json, "name");
  if (name_field) {
    jsonType_t type = json_getType(name_field);
    if (type == JSON_TEXT) {
      game_name = json_getValue(name_field);
    }
  }

  // Clean up
  free(buffer);

  return game_name;
}

// Extract game name from SHN file
std::string extract_game_name_from_shn(const std::string &file_path) {
  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_file(file_path.c_str());

  if (!result) {
    etaHEN_log("XML parse error: %s", result.description());
    return "Unknown Game";
  }

  pugi::xml_node trainer = doc.child("Trainer");
  if (trainer) {
    return trainer.attribute("Game").value();
  }

  return "Unknown Game";
}

// Update cache for a specific directory and file type
// Update cache for a specific directory and file type
void update_cache_for_dir(
    const std::string &dir_path, const std::string &cache_path,
    const std::string &file_ext,
    std::function<std::string(const std::string &)> name_extractor) {
  static std::string last_ext = "";
  static time_t last_notify_time = 0;

  // kadorna1: read the index once; scanning it for every downloaded file was
  // quadratic and left the utility daemon busy for a long time.
  std::unordered_set<std::string> cached_filenames;
  bool needs_newline = false;
  {
    std::ifstream existing(cache_path, std::ios::binary);
    if (existing.is_open()) {
      std::string line;
      while (std::getline(existing, line)) {
        if (!line.empty() && line.back() == '\r')
          line.pop_back();
        size_t separator = line.find('=');
        if (separator != std::string::npos)
          cached_filenames.insert(line.substr(0, separator));
      }
      existing.clear();
      existing.seekg(0, std::ios::end);
      if (existing.tellg() > 0) {
        existing.seekg(-1, std::ios::end);
        char last_char = '\n';
        existing.get(last_char);
        needs_newline = last_char != '\n';
      }
    }
  }

  // Open cache file in append mode
  std::ofstream cache_file(cache_path, std::ios::app);
  if (!cache_file.is_open()) {
    etaHEN_log("Failed to open cache file: %s", cache_path.c_str());
    return;
  }

  if (needs_newline)
    cache_file << '\n';

  DIR *dir = opendir(dir_path.c_str());
  if (!dir) {
    etaHEN_log("Failed to open directory: %s", dir_path.c_str());
    return;
  }

  int total_files = 0;
  int new_entries = 0;

  // Count total files first for progress reporting
  struct dirent *entry;
  while ((entry = readdir(dir)) != nullptr) {
    std::string filename = entry->d_name;
    if (filename.size() > file_ext.size() &&
        filename.substr(filename.size() - file_ext.size()) == file_ext) {
      total_files++;
    }
  }

  // Reset directory position
  rewinddir(dir);

  int processed = 0;

  // Process each file
  while ((entry = readdir(dir)) != nullptr) {
    std::string filename = entry->d_name;

    // Skip if not the right file extension
    if (filename.size() <= file_ext.size() ||
        filename.substr(filename.size() - file_ext.size()) != file_ext) {
      continue;
    }

    // Only notify if 6 seconds have passed or if we're processing a new
    // extension
    if (last_ext != file_ext) {
      notify(true, "Processing %s files: (%d total files)", file_ext.c_str(),
             total_files);
      last_ext = file_ext;
    } else if (time(NULL) - last_notify_time >= 6) {
      etaHEN_log("Processing %s files: (%d/%d)", file_ext.c_str(), processed,
                 total_files);
      last_notify_time = time(NULL);
    }
    processed++;

    // Check if entry already exists
    if (!cached_filenames.insert(filename).second) {
      continue; // Skip existing entries
    }

    // Extract game name
    std::string full_path = dir_path + "/" + filename;
    std::string game_name = name_extractor(full_path);

    // Add to cache with proper line ending
    cache_file << filename << "=" << game_name << '\n';
    new_entries++;
  }

  closedir(dir);
  cache_file.close();

  notify(true,
         "Completed processing %s files. Added %d new entries out of %d "
         "total files.",
         file_ext.c_str(), new_entries, total_files);
}

// Main caching function
void update_cheat_caches() {
  etaHEN_log("Starting cheat cache update...");

  // Create directories if they don't exist
  mkdir("/data/etaHEN/cheats", 0777);
  mkdir("/data/etaHEN/cheats/shn", 0777);
  mkdir("/data/etaHEN/cheats/mc4", 0777);
  mkdir("/data/etaHEN/cheats/json", 0777);

  // Update JSON cache
  update_cache_for_dir("/data/etaHEN/cheats/json",
                       "/data/etaHEN/cheats/json.txt", ".json",
                       extract_game_name_from_json);

  // Update SHN cache
  update_cache_for_dir("/data/etaHEN/cheats/shn", "/data/etaHEN/cheats/shn.txt",
                       ".shn", extract_game_name_from_shn);

  // For MC4, since we don't have a specific extraction method,
  // we'll use a simple lambda that returns a placeholder
  update_cache_for_dir("/data/etaHEN/cheats/mc4", "/data/etaHEN/cheats/mc4.txt",
                       ".mc4", [](const std::string &path) {
                         // Extract filename without path and extension
                         size_t lastSlash = path.find_last_of('/');
                         size_t lastDot = path.find_last_of('.');
                         std::string filenameWithoutExt = path.substr(
                             lastSlash + 1, lastDot - lastSlash - 1);
                         return filenameWithoutExt;
                       });

  etaHEN_log("Cheat cache update completed.");
}

void *ReloadCheatsCache(void *) {
  update_cheat_caches();
  return MakeInitialCheatCache(NULL);
}
