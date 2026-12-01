#pragma once
#include <string>
#include <vector>

struct option {
  std::string name;
  std::string command;
  std::string args;
};

class Config {
public:
  Config(const Config &) = delete;
  Config &operator=(const Config &);
  static Config &getInstance();

  std::string _HOME;
  std::string _CONFIG_PATH;
  std::string color_pallet_path;
  std::vector<option> options;

private:
  Config(std::string config_path = "");
};
