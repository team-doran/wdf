#pragma once
#ifndef NETWORK_H
#define NETWORK_H

#include <iostream>

struct drive_info {
	std::string drive_letter;
	std::string remote_name;
	std::string size;
	std::string used;
	std::string available;
	std::string percent_used;
};

int get_mapped_drives(struct drive_info drives[]);

#endif#pragma once
