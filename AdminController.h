#pragma once
#include <string>
#include <vector>
#include "Admin.h"

class AdminController {
private:
	std::vector<Admin>admins;
	int nextAdminID = 1;

public:

	const std::vector<Admin>& index() const;

	bool store(const std::wstring& fullName, const std::wstring& position);

	bool update(int index, const std::wstring& fullName, const std::wstring& position);

	bool destroy(int index);
};

