// Parse inputs and return true/false for switches or the value of the argument if it is a parameter.
#include "argparse.h"

/// <summary>
/// 
/// </summary>
/// <param name="arg_name"></param>
/// <param name="argc"></param>
/// <param name="argv"></param>
/// <returns></returns>
std::string get_arg_value(const char* arg_name, int argc, char* argv[]) {
	for (int i = 1; i < argc; ++i) {
		if (std::string(argv[i]) == arg_name && i + 1 < argc) {
			return argv[i + 1];
		}
	}
	return "";
}

/// <summary>
/// 
/// </summary>
/// <param name="arg_name"></param>
/// <param name="argc"></param>
/// <param name="argv"></param>
/// <returns></returns>
bool has_arg(const char* arg_name, int argc, char* argv[]) {
	for (int i = 1; i < argc; ++i) {
		if (std::string(argv[i]) == arg_name) {
			return true;
		}
	}
	return false;
}