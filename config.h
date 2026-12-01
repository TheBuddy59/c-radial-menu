#pragma once
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>
struct option {
  std::string name;
  std::string command;
  std::string args;
};

struct submenu {
  std::string name;
  std::vector<option> menu;
};

class Config {
public:
  Config(const Config &) = delete;
  Config &operator=(const Config &);
  static Config &getInstance();
  void interactiveAdd();
  void interactiveRemove();

  std::string _HOME;
  std::string _CONFIG_PATH;
  std::string color_pallet_path;
  std::vector<option> options;
  std::unordered_map<std::string, submenu> subMenus;
  void config(std::string config = {});

private:
  Config(std::string config_path = "");
};
