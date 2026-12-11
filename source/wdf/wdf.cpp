// wdf.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <algorithm>
#include <iostream>
#include "argparse.h"
#include "globals.h"
#include "helper.h"
#include "network.h"

std::string UNITS = GB;

/// <summary>
/// Validate that the units input is one of the units supported
/// </summary>
/// <param name="units"></param>
/// <returns></returns>
bool valid_units(const std::string& units) {
	return std::find(VALID_UNITS.begin(), VALID_UNITS.end(), units) != VALID_UNITS.end();
}

/// <summary>
/// See if unites was input and set a default if not (or if not valid)
/// </summary>
void set_units(int argc, char* argv[]) {
	if (has_arg("--units", argc, argv) || has_arg("-u", argc, argv)) {
		if (has_arg("--units", argc, argv)) {
			UNITS = get_arg_value("--units", argc, argv);
		}
		else {
			UNITS = get_arg_value("-u", argc, argv);
		}
		// Ensure the input is in uppercase
		std::transform(UNITS.begin(), UNITS.end(), UNITS.begin(), ::toupper);
	}
	else {
		UNITS = GB;
	}
	if (!valid_units(UNITS)) {
		UNITS = GB;
	}
}

/// <summary>
/// Check to see if a drive qas specified with the -d parameter. If so, capitalise and use only the first letter. Otherwisw set *
/// </summary>
/// <param name="argc"></param>
/// <param name="argv"></param>
/// <returns></returns>
std::string set_drive_letter(int argc, char* argv[]) {
	std::string drive = get_arg_value("-d", argc, argv);

	if (!drive.empty()) {
		// Make string upper case
		std::transform(drive.begin(), drive.end(), drive.begin(), ::toupper);
		// Take the first character - currently only looking at disk drives
		drive = drive[0];
		std::cout << "Drive specified: " << drive << "\n";
	}
	else {
		drive = ALL_DRIVES;
		std::cout << "Checking all available drives.\n";
	}

	return drive;
}

/// <summary>
/// Main start point - argc is count of arguments, argv is list of arguments
/// </summary>
/// <param name="argc"></param>
/// <param name="argv"></param>
/// <returns></returns>
int main(int argc, char* argv[])
{
	if (has_arg("--help", argc, argv) || has_arg("-h", argc, argv)) {
		std::cout << "Usage: df [options]\n";
		std::cout << "Options:\n";
		std::cout << "  --help        Show this help message\n";
		std::cout << "  -d <device>   Specify a disk drive\n";
		std::cout << "  -u            Units (default is GB)\n";
		return 0;
	}

	std::string drive = set_drive_letter(argc, argv);
	set_units(argc, argv);

	drive_info net_drives[MAX_DRIVES];
	int net_drives_count = get_mapped_drives(net_drives);

	process_drives(drive, net_drives, net_drives_count, UNITS);
	std::cout << "\n";
}

