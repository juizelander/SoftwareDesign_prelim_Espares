#include "BookController.h"
const std::vector<Book>& BookController::index() const {

	return books;

}

bool BookController::store(const std::wstring& title, const std::wstring& author, const std::wstring& isbn) {

	if (title.empty() || author.empty() || isbn.empty()) {

		return false;

	}

	books.push_back({ title, author, isbn });

	return true;
}

bool BookController::update(int index, const std::wstring& isbn, const std::wstring& title, const std::wstring& author) {

	if (index < 0 || index >= static_cast<int>(books.size())) {

		return false;

	}

	if (title.empty() || author.empty() || isbn.empty()) {

		return false;

	}


	books[index].title = title;

	books[index].author = author;

	books[index].isbn = isbn;

	return true;
}

bool BookController::destroy(int index) {

	if (index < 0 || index >= static_cast<int>(books.size())) {

		return false;

	}

	books.erase(books.begin() + index);

	return true;
}
