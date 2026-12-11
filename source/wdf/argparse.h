#pragma once
#ifndef ARGPARSE_H
#define ARGPARSE_H

#include <iostream>

bool has_arg(const char* arg_name, int argc, char* argv[]);
std::string get_arg_value(const char* arg_name, int argc, char* argv[]);

#endif#pragma once