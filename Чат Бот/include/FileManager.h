#pragma once

#include <string>
#include <vector>

class FileManager {
public:
  std::vector<std::string> readFile(const std::string &directory) const;
  void writeFile(const std::string &directory,
                 const std::vector<std::string> &data) const;
};