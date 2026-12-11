#include <windows.h>
#include <winnetwk.h>
#include <string>
#include "network.h"

#pragma comment(lib, "mpr.lib")

/// <summary>
/// Enumerate mapped drives - return a count of what we found
/// </summary>
/// <param name="drives"></param>
/// <returns></returns>
int get_mapped_drives(drive_info drives[]) {
	HANDLE hEnum;
	int di_count = 0;

	if (WNetOpenEnum(RESOURCE_CONNECTED, RESOURCETYPE_DISK, RESOURCEUSAGE_CONNECTABLE, NULL, &hEnum) == NO_ERROR) {
		BYTE ucBuffer[0x4000];

		for (;;) {
			DWORD dwCount = -1, dwBufferSize = sizeof(ucBuffer);
			int enum_rc = WNetEnumResource(hEnum, &dwCount, ucBuffer, &dwBufferSize);

			if (enum_rc == NO_ERROR) {
				DWORD dwIdx;
				NETRESOURCE* lpNr = (NETRESOURCE*)ucBuffer;

				for (dwIdx = 0; dwIdx < dwCount; dwIdx++) {
					NETRESOURCE* lpItem = &lpNr[dwIdx];

					// Convert the information we gor into strings - share (UNC) and disk letter
					std::wstring ws(lpItem->lpRemoteName);
					std::string shareName = std::string(ws.begin(), ws.end());
					std::wstring wsLocal(lpItem->lpLocalName); // ? lpItem->lpLocalName : L"");
					std::string localName = std::string(wsLocal.begin(), wsLocal.end());

					// Put the information into a struct we defined, then add to the list
					drive_info di;
					di.drive_letter = localName;
					di.remote_name = shareName;
					drives[di_count] = di;
					di_count++;
				}

				continue;
			}

			break;
		}

		// Release the handle we had
		int dummy = WNetCloseEnum(hEnum);
	}

	return di_count;
}