#include "AdminController.h"
#include <sstream>
#include <iomanip>
const std::vector<Admin>& AdminController::index() const {

	return admins;

}

bool AdminController::store(const std::wstring& fullName, const std::wstring& position) {

	if (fullName.empty() || position.empty()) {

		return false;

	}

	std::wstringstream ss;
	ss << L"ADM_" << std::setw(3) << std::setfill(L'0') << nextAdminID++;

	Admin newAdmin;
	newAdmin.adminID = ss.str();
	newAdmin.fullName = fullName;
	newAdmin.position = position;

	admins.push_back(newAdmin);

	return true;
}

bool AdminController::update(int index, const std::wstring& fullName, const std::wstring& position) {

	if (index < 0 || index >= static_cast<int>(admins.size())) {

		return false;

	}

	if (fullName.empty() || position.empty()) {

		return false;

	}

	admins[index].fullName = fullName;

	admins[index].position = position;

	return true;
}

bool AdminController::destroy(int index) {

	if (index < 0 || index >= static_cast<int>(admins.size())) {

		return false;

	}

	admins.erase(admins.begin() + index);

	return true;
}
