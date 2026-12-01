#include "config.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <nlohmann/json.hpp>
#include <unordered_map>

namespace fs = std::filesystem;
using json = nlohmann::json;

Config &Config::getInstance() {
  static Config instance;
  return instance;
}

Config::Config(std::string config_path)
    : _HOME(std::getenv("HOME") ? std::getenv("HOME") : ""),
      _CONFIG_PATH(
          (std::getenv("XDG_CONFIG_HOME")
               ? std::string(std::getenv("XDG_CONFIG_HOME")).append("/crmenu/")
               : _HOME + ("/.config/crmenu/"))),
      color_pallet_path("N/A") {
  if (!config_path.empty()) {
    _CONFIG_PATH = config_path;
  }
  if (!fs::exists(_CONFIG_PATH) & !config_path.empty()) {
    std::cerr << "Config path " << _CONFIG_PATH << " does not exist"
              << std::endl;
    exit(1);
  } else if (fs::exists(_CONFIG_PATH) & !fs::is_directory(_CONFIG_PATH)) {
    std::cerr << "path " << _CONFIG_PATH << " is occupied by a file"
              << std::endl;
  } else if (!fs::exists(_CONFIG_PATH + "/config.json")) {
    if (!fs::exists(_CONFIG_PATH)) {
      bool success = fs::create_directory(_CONFIG_PATH);
      if (!success) {
        std::cerr << "Failed to create default config directory at "
                  << _CONFIG_PATH << std::endl;
        exit(1);
      }
    }
    // start write default config
    json config = {
        {"color_pallet_path", _HOME + "/.cache/wal/colors.json"},
        {"options",
         json::array({{{"name", "exit"}, {"command", "EXIT"}, {"args", ""}}})}};
    std::ofstream CONFIG_FILE_OBJECT =
        std::ofstream(_CONFIG_PATH + "/config.json");
    if (CONFIG_FILE_OBJECT.is_open()) {
      CONFIG_FILE_OBJECT << std::setw(4) << config << std::endl;
      CONFIG_FILE_OBJECT.close();
      std::cout << "wrote default config to " << _CONFIG_PATH;
      exit(0);
    } else {
      std::cerr << "Could not write to config at " << _CONFIG_PATH << std::endl;
      exit(1);
    }
  } else if (fs::exists(_CONFIG_PATH) &
             fs::exists(_CONFIG_PATH + "/config.json")) {
    json config;
    std::ifstream load_File = std::ifstream(_CONFIG_PATH + "/config.json");
    if (load_File.is_open()) {
      load_File >> config;
      load_File.close();
    } else {
      std::cerr << "failed to load config from " << _CONFIG_PATH << std::endl;
    }
    try {
      color_pallet_path = config["color_pallet_path"].get<std::string>();
    } catch (json::parse_error &err) {
      std::cerr << "json parse_error #" << err.id << std::endl
                << err.what() << std::endl;
    }
    try {
      json to = config["options"].get<json>();

      option obj;
      for (uint x = 0; x < to.size(); x++) {
        std::cout << to[x]["name"].get<std::string>() << std::endl;
        if (to[x].contains("menu")) {
          std::vector<option> subobjs;
          json menu = to[x]["menu"].get<json>();
          std::string name = to[x]["name"].get<std::string>();
          obj.name = name;
          obj.command = "SUBMENU";
          obj.args = "";
          this->options.push_back(obj);
          obj.name = "back";
          obj.command = "BACK";
          obj.args = "";
          subobjs.push_back(obj);
          for (uint y = 0; y < menu.size(); y++) {
            obj.name = menu[y]["name"].get<std::string>();
            obj.command = menu[y]["command"].get<std::string>();
            obj.args = menu[y]["args"].get<std::string>();
            subobjs.push_back(obj);
          }
          submenu smen;
          smen.name = name;
          smen.menu = subobjs;
          this->subMenus.emplace(name, smen);
        } else {
          obj.name = to[x]["name"].get<std::string>();
          obj.command = to[x]["command"].get<std::string>();
          obj.args = to[x]["args"].get<std::string>();
          this->options.push_back(obj);
        }
      }
    } catch (json::parse_error &err) {
      std::cerr << "json parse_error #" << err.id << std::endl
                << err.what() << std::endl;
    }
  }
}