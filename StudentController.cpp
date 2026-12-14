#include "StudentController.h"
#include <sstream>
#include <iomanip>
const std::vector<Student>& StudentController::index() const {

	return students;

}

bool StudentController::store(const std::wstring& fullName, const std::wstring& course, const std::wstring& yearLevel, const std::wstring& department) {

	if (fullName.empty() || course.empty() || yearLevel.empty() || department.empty()) {

		return false;

	}

	std::wstringstream ss;
	ss << L"STU_" << std::setw(3) << std::setfill(L'0') << nextStudentID++;

	Student newStudent;
	newStudent.studentID = ss.str();
	newStudent.fullName = fullName;
	newStudent.course = course;
	newStudent.yearLevel = yearLevel;
	newStudent.department = department;

	students.push_back(newStudent);

	return true;
}

bool StudentController::update(int index, const std::wstring& fullName, const std::wstring& course, const std::wstring& yearLevel, const std::wstring& department) {

	if (index < 0 || index >= static_cast<int>(students.size())) {

		return false;

	}

	if (fullName.empty() || course.empty() || yearLevel.empty() || department.empty()) {

		return false;

	}

	students[index].fullName = fullName;

	students[index].course = course;

	students[index].yearLevel = yearLevel;

	students[index].department = department;

	return true;
}

bool StudentController::destroy(int index) {

	if (index < 0 || index >= static_cast<int>(students.size())) {

		return false;

	}

	students.erase(students.begin() + index);

	return true;
}
