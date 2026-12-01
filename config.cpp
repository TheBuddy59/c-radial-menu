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

void Config::interactiveAdd() {
  std::string filePath = _CONFIG_PATH + "/config.json";
  std::ifstream inFile(filePath);
  if (!inFile.is_open()) {
    std::cerr << "Could not open " << filePath << std::endl;
    exit(1);
  }
  json j;
  inFile >> j;
  inFile.close();

  auto &options = j["options"];
  json *targetArray = &options;

  std::cout << "Where would you like to add the item?\n"
            << "1. Main page\n"
            << "2. Existing subfolder\n"
            << "3. Create a new subfolder\n"
            << "Choice (1-3): ";
  std::string choiceStr;
  std::getline(std::cin, choiceStr);
  int choice = std::stoi(choiceStr);

  if (choice == 2) {
    std::vector<int> folderIndices;
    std::cout << "\nExisting subfolders:\n";
    for (size_t i = 0; i < options.size(); ++i) {
      if (options[i].contains("menu")) {
        folderIndices.push_back(i);
        std::cout << folderIndices.size() << ". "
                  << options[i]["name"].get<std::string>() << "\n";
      }
    }
    if (folderIndices.empty()) {
      std::cout << "No subfolders exist. Adding to main page instead.\n";
    } else {
      std::cout << "Select subfolder: ";
      std::string subChoiceStr;
      std::getline(std::cin, subChoiceStr);
      int subChoice = std::stoi(subChoiceStr) - 1;
      if (subChoice >= 0 && subChoice < (int)folderIndices.size()) {
        targetArray = &options[folderIndices[subChoice]]["menu"];
      }
    }
  } else if (choice == 3) {
    std::cout << "New subfolder name: ";
    std::string folderName;
    std::getline(std::cin, folderName);

    std::cout << "\nCurrent main page items (0 = Top, " << options.size()
              << " = Bottom):\n";
    for (size_t i = 0; i < options.size(); ++i) {
      std::cout << i << ": " << options[i]["name"].get<std::string>() << "\n";
    }
    std::cout << "Insert subfolder at index (0-" << options.size() << "): ";
    std::string idxStr;
    std::getline(std::cin, idxStr);
    int idx = std::max(0, std::min((int)options.size(), std::stoi(idxStr)));

    json newFolder = {{"name", folderName}, {"menu", json::array()}};
    options.insert(options.begin() + idx, newFolder);
    targetArray = &options[idx]["menu"];
  }

  // Ask for position inside the target list (Main page or Subfolder)
  int insertIdx = 0;
  if (!targetArray->empty()) {
    std::cout << "\nCurrent items in target list (0 = Top, "
              << targetArray->size() << " = Bottom):\n";
    for (size_t i = 0; i < targetArray->size(); ++i) {
      std::cout << i << ": " << (*targetArray)[i]["name"].get<std::string>()
                << "\n";
    }
    std::cout << "Insert item at index (0-" << targetArray->size() << "): ";
    std::string idxStr;
    std::getline(std::cin, idxStr);
    insertIdx =
        std::max(0, std::min((int)targetArray->size(), std::stoi(idxStr)));
  }

  // Prompt for item details
  std::string name, command, args;
  std::cout << "Item name: ";
  std::getline(std::cin, name);

  while (true) {
    std::cout << "Full file path to command (e.g., /usr/bin/app): ";
    std::getline(std::cin, command);

    if (command.empty()) {
      std::cerr << "Error: Command cannot be empty.\n";
      continue;
    }

    // 1. Expand leading '~' to _HOME if used
    if (command[0] == '~') {
      if (command.size() == 1 || command[1] == '/') {
        command.replace(0, 1, _HOME);
      }
    }

    // 2. Allow built-in special keyword if needed (optional, remove if
    // undesired)
    if (command == "EXIT") {
      break;
    }

    fs::path cmdPath(command);

    // 3. Enforce an explicit path (must be absolute, rejecting bare names like
    // "steam")
    if (!cmdPath.is_absolute()) {
      std::cerr << "Error: Please provide an absolute file path starting with "
                   "'/' or '~/'.\n";
      continue;
    }

    // 4. Verify the file actually exists and is not a directory
    std::error_code ec;
    if (!fs::exists(cmdPath, ec) || fs::is_directory(cmdPath, ec)) {
      std::cerr << "Error: File does not exist or is a directory: " << cmdPath
                << "\n";
      continue;
    }

    // 5. Verify the file has executable permissions
    auto perms = fs::status(cmdPath, ec).permissions();
    bool isExecutable =
        (perms & (fs::perms::owner_exec | fs::perms::group_exec |
                  fs::perms::others_exec)) != fs::perms::none;
    if (!isExecutable) {
      std::cerr << "Error: File is not executable: " << cmdPath << "\n";
      continue;
    }

    // Normalize the path (resolves any '..' or duplicate slashes)
    command = fs::weakly_canonical(cmdPath, ec).string();
    break;
  }

  std::cout << "Arguments (leave blank if none): ";
  std::getline(std::cin, args);

  json newItem = {{"name", name}, {"command", command}, {"args", args}};
  targetArray->insert(targetArray->begin() + insertIdx, newItem);

  std::ofstream outFile(filePath);
  outFile << std::setw(4) << j << std::endl;
  std::cout << "Successfully added '" << name << "'!\n";
}

void Config::interactiveRemove() {
  std::string filePath = _CONFIG_PATH + "/config.json";
  std::ifstream inFile(filePath);
  if (!inFile.is_open()) {
    std::cerr << "Could not open " << filePath << std::endl;
    exit(1);
  }
  json j;
  inFile >> j;
  inFile.close();

  auto &options = j["options"];
  if (options.empty()) {
    std::cout << "Config has no items to remove.\n";
    return;
  }

  std::cout << "Main page items:\n";
  for (size_t i = 0; i < options.size(); ++i) {
    std::cout << i << ": " << options[i]["name"].get<std::string>()
              << (options[i].contains("menu") ? " [Subfolder]" : "") << "\n";
  }

  std::cout << "Select index to remove or inspect: ";
  std::string idxStr;
  std::getline(std::cin, idxStr);
  int idx = std::stoi(idxStr);

  if (idx < 0 || idx >= (int)options.size()) {
    std::cerr << "Invalid index.\n";
    return;
  }

  if (options[idx].contains("menu")) {
    std::cout << "\n'" << options[idx]["name"].get<std::string>()
              << "' is a subfolder.\n"
              << "1. Delete the entire subfolder\n"
              << "2. Remove an item inside this subfolder\n"
              << "Choice (1-2): ";
    std::string subChoice;
    std::getline(std::cin, subChoice);

    if (subChoice == "2") {
      auto &menu = options[idx]["menu"];
      if (menu.empty()) {
        std::cout << "Subfolder is empty.\n";
        return;
      }
      for (size_t i = 0; i < menu.size(); ++i) {
        std::cout << i << ": " << menu[i]["name"].get<std::string>() << "\n";
      }
      std::cout << "Select item index to remove: ";
      std::string itemIdxStr;
      std::getline(std::cin, itemIdxStr);
      int itemIdx = std::stoi(itemIdxStr);

      if (itemIdx >= 0 && itemIdx < (int)menu.size()) {
        std::string removedName = menu[itemIdx]["name"];
        menu.erase(menu.begin() + itemIdx);
        std::cout << "Removed '" << removedName << "'.\n";
      } else {
        std::cerr << "Invalid index.\n";
        return;
      }
    } else {
      std::string removedName = options[idx]["name"];
      options.erase(options.begin() + idx);
      std::cout << "Removed subfolder '" << removedName << "'.\n";
    }
  } else {
    std::string removedName = options[idx]["name"];
    options.erase(options.begin() + idx);
    std::cout << "Removed '" << removedName << "'.\n";
  }

  std::ofstream outFile(filePath);
  outFile << std::setw(4) << j << std::endl;
}
