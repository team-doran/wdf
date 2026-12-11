#include <vector>

#pragma once
#ifndef GLOBALS_H
#define GLOBALS_H

// Drive letters A-Z
const int MAX_DRIVES = 26;

// Supported units for output
const std::string KB = "KB";
const std::string MB = "MB";
const std::string GB = "GB";

const std::vector<std::string> VALID_UNITS = { KB, MB, GB };

// If no drive specified
const std::string ALL_DRIVES = "*";

#endif
#pragma once
