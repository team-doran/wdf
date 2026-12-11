#include <iostream>
#include <string>
#include <windows.h>
#include "globals.h"
#include "network.h"
#include "helper.h"

std::string display_units = GB;
const int display_kb = 1024;
const int display_mb = (1024 * 1024);
const int display_gb = (1024 * 1024 * 1024);

struct columns_sizes_def {
	std::size_t filesystem = 0;
	std::size_t size = 0;
	std::size_t used = 0;
	std::size_t available = 0;
	std::size_t percent_used = 0;
	std::size_t mounted_on = 0;
};

/// <summary>
/// Fetch space used information for drive. If it's mapped and we know the UNC then display that too
/// </summary>
/// <param name="drive"></param>
/// <param name="shareName"></param>
/// <returns></returns>
static bool get_drive_detail(const std::string& drive, const std::string& shareName, drive_info& di) {
	std::string rootPath = drive + ":\\";
	if (!shareName.empty()) {
		rootPath = shareName + "\\";
	}

	// Figure out units to use raw data is in bytes
	int display = display_kb;
	std::string display_text = KB;

	if (display_units == MB) {
		display = display_mb;
		display_text = MB;
	}
	if (display_units == GB) {
		display = display_gb;
		display_text = GB;
	}

	ULARGE_INTEGER freeBytesAvailable;
	ULARGE_INTEGER totalNumberOfBytes;
	ULARGE_INTEGER totalNumberOfFreeBytes;

	BOOL result = GetDiskFreeSpaceExA(rootPath.c_str(), &freeBytesAvailable, &totalNumberOfBytes, &totalNumberOfFreeBytes);
	
	if (result) {
		di.drive_letter = drive;
		di.remote_name = rootPath;
		di.size = std::to_string(totalNumberOfBytes.QuadPart / display) + display_text;
		di.used = std::to_string((totalNumberOfBytes.QuadPart - totalNumberOfFreeBytes.QuadPart) / display) + display_text;
		di.available = std::to_string(totalNumberOfFreeBytes.QuadPart / display) + display_text;
		di.percent_used = std::to_string((totalNumberOfBytes.QuadPart - totalNumberOfFreeBytes.QuadPart) * 100 / totalNumberOfBytes.QuadPart) + "%";
		return true;
	}
	else {
		// Might fail if a UNC and the server is not there....
		std::cout << "Error getting disk space for drive " << drive << "\n";
		return false;
	}
}

/// <summary>
/// This checks a drive latter against a list of known mapped drives to figure out if we should show the UNC in the output
/// </summary>
/// <param name="drive"></param>
/// <param name="net_drives"></param>
/// <param name="net_drives_count"></param>
/// <returns></returns>
static std::string get_drive_share(const std::string& drive, const drive_info* net_drives, int net_drives_count) {
	for (int i = 0; i < net_drives_count; i++) {
		// API for drive letters has no :, but for net resources the colon is present
		std::string test_drive = drive + ":";

		if (net_drives[i].drive_letter == test_drive) {
			return net_drives[i].remote_name;
		}
	}
	return "";
}

/// <summary>
/// Pad a string to a given sizs
/// </summary>
/// <param name="input"></param>
/// <param name="length"></param>
/// <returns></returns>
static std::string pad_string(const std::string& input, const std::size_t length) {
	std::string output = input;
	while (output.length() < length) {
		output += " ";
	}
	return output;
}

/// <summary>
/// Write the contents of the disk_info struct as a single line using the columns_sizes_def struct to decide
/// on the size of each string
/// </summary>
/// <param name="line"></param>
/// <param name="cd"></param>
static void write_line(const drive_info line, const columns_sizes_def cd) {
	std::cout << pad_string(line.drive_letter, cd.filesystem) << "\t" <<
		pad_string(line.size, cd.size) << "\t" <<
		pad_string(line.used, cd.used) << "\t" <<
		pad_string(line.available, cd.available) << "\t" <<
		pad_string(line.percent_used, cd.percent_used) << "\t" <<
		pad_string(line.remote_name, cd.mounted_on) << "\n";
}

/// <summary>
/// Use the populated array of drive_info to output what we found
/// </summary>
/// <param name="di"></param>
/// <param name="drive_count"></param>
static void show_detail(const drive_info* di, const int drive_count) {
	// Use the drive_info struct to set the header test for each column
	drive_info headers;
	headers.drive_letter = "Filesystem";
	headers.size = "Size";
	headers.used = "Used";
	headers.available = "Available";
	headers.percent_used = "Use%";
	headers.remote_name = "Mounted on";

	// Use the header information to set the initial column widths
	columns_sizes_def columns_sizes;
	columns_sizes.filesystem = headers.drive_letter.length();
	columns_sizes.size = headers.size.length();
	columns_sizes.used = headers.used.length();
	columns_sizes.available = headers.available.length();
	columns_sizes.percent_used = headers.percent_used.length();

	// Now check to see if any of the data exceeds the column width we have, and increase if so
	for (int i = 0; i < drive_count; i++) {
		if (di[i].drive_letter.length() > columns_sizes.filesystem) {
			columns_sizes.filesystem = di[i].drive_letter.length();
		}
		if (di[i].size.length() > columns_sizes.size) {
			columns_sizes.size = di[i].size.length();
		}
		if (di[i].used.length() > columns_sizes.used) {
			columns_sizes.used = di[i].used.length();
		}
		if (di[i].available.length() > columns_sizes.available) {
			columns_sizes.available = di[i].available.length();
		}
		if (di[i].percent_used.length() > columns_sizes.percent_used) {
			columns_sizes.percent_used = di[i].percent_used.length();
		}
		if (di[i].remote_name.length() > columns_sizes.mounted_on) {
			columns_sizes.mounted_on = di[i].remote_name.length();
		}
	}

	// Use the write_line function to show the headers
	write_line(headers, columns_sizes);

	// Now loop through the struct with the disks to show that detail
	for (int i = 0; i < drive_count; i++) {
		write_line(di[i], columns_sizes);
	}
}

/// <summary>
/// Process all logical volumes we see. Input includes a specific drive letter (or *) and a list of known mapped drives
/// </summary>
/// <param name="drive"></param>
/// <param name="net_drives"></param>
/// <param name="net_drives_count"></param>
/// <param name="units"></param>
void process_drives(const std::string& drive, const drive_info* net_drives, int net_drives_count, const std::string& units) {
	// Set this global so we don't need to pass it to the next function
	display_units = units;

	// Fetch all logical drives
	DWORD drives = 2048;
	char lpBuffer[2048];
	DWORD test;
	test = GetLogicalDriveStringsA(drives, (LPSTR)lpBuffer);
	
	std::size_t idx = 0;
	drive_info di_list[MAX_DRIVES];
	int drive_count = 0;

	// Loop through all logical drives
	while (lpBuffer[idx] != NULL) {
		std::string thisDrive = lpBuffer + idx;
		thisDrive = thisDrive[0];

		if (thisDrive == drive || drive == ALL_DRIVES) {
			// Check to see if this is mapped and has a known UNC - the return will be empty if not
			std::string share = get_drive_share(thisDrive, net_drives, net_drives_count);

			// Now fetch the detail - space used etc. Returns a formatted string or empty
			drive_info di;
			bool success = get_drive_detail(thisDrive, share, di);

			if (success) {
				// Append to the list of output for drives
				di_list[drive_count] = di;
				drive_count++;
			}
		}

		idx += strlen(lpBuffer + idx) + 1;
	}

	// If we found any then show the output strings we gor with the details
	if (drive_count > 0) {
		show_detail(di_list, drive_count);
	}
	else {
		std::cout << "No drives found.\n";
	}
}