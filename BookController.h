#pragma once
#include <string>
#include <vector>
#include "Book.h"

class BookController {
private:
	std::vector<Book>books;

public:

	const std::vector<Book>& index() const;

	bool store(const std::wstring& title, const std::wstring& author, const std::wstring& isbn);

	bool update(int index, const std::wstring& isbn, const std::wstring& title, const std::wstring& author);

	bool destroy(int index);
};

