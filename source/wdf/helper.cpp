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

/// <summary>
/// Fetch space used information for drive. If it's mapped and we know the UNC then display that too
/// </summary>
/// <param name="drive"></param>
/// <param name="shareName"></param>
/// <returns></returns>
std::string get_drive_detail(const std::string& drive, const std::string& shareName) {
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
		std::string data = drive + "\t\t" + std::to_string(totalNumberOfBytes.QuadPart / display) + display_text + "\t" +
			std::to_string((totalNumberOfBytes.QuadPart - totalNumberOfFreeBytes.QuadPart) / display) + display_text + "\t" +
			std::to_string(totalNumberOfFreeBytes.QuadPart / display) + display_text + "\t" +
			std::to_string((totalNumberOfBytes.QuadPart - totalNumberOfFreeBytes.QuadPart) * 100 / totalNumberOfBytes.QuadPart) + "%\t" +
			rootPath;
		return data;
	}
	else {
		// Might fail if a UNC and the server is not there....
		std::cout << "Error getting disk space for drive " << drive << "\n";
		return "";
	}
}

/// <summary>
/// This checks a drive latter against a list of known mapped drives to figure out if we should show the UNC in the output
/// </summary>
/// <param name="drive"></param>
/// <param name="net_drives"></param>
/// <param name="net_drives_count"></param>
/// <returns></returns>
std::string get_drive_share(const std::string& drive, const drive_info* net_drives, int net_drives_count) {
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
	
	int idx = 0;
	std::string all_disks[26];
	int drive_count = 0;

	// Loop through all logical drives
	while (lpBuffer[idx] != NULL) {
		std::string thisDrive = lpBuffer + idx;
		thisDrive = thisDrive[0];

		if (thisDrive == drive || drive == ALL_DRIVES) {
			// Check to see if this is mapped and has a known UNC - the return will be empty if not
			std::string share = get_drive_share(thisDrive, net_drives, net_drives_count);

			// Now fetch the detail - space used etc. Returns a formatted string or empty
			std::string output = get_drive_detail(thisDrive, share);

			if (!output.empty()) {
				// Append to the list of output for drives
				all_disks[drive_count] = output;
				drive_count++;
			}
		}

		idx += strlen(lpBuffer + idx) + 1;
	}

	// If we found any then show the output strings we gor with the details
	if (drive_count > 0) {
		std::cout << "\nFilesystem\tSize\tUsed\tAvail\tUse%\tMounted on\n";

		for (int i = 0; i < drive_count; i++) {
			std::cout << all_disks[i] << "\n";
		}
	}
	else {
		std::cout << "No drives found.\n";
	}
}