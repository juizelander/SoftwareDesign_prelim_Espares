#pragma once
#include <string>
#include <vector>
#include "Student.h"

class StudentController {
private:
	std::vector<Student>students;
	int nextStudentID = 1;

public:

	const std::vector<Student>& index() const;

	bool store(const std::wstring& fullName, const std::wstring& course, const std::wstring& yearLevel, const std::wstring& department);

	bool update(int index, const std::wstring& fullName, const std::wstring& course, const std::wstring& yearLevel, const std::wstring& department);

	bool destroy(int index);
};

