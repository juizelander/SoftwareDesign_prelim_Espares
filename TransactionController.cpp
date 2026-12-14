#include "TransactionController.h"
#include <sstream>
#include <iomanip>

TransactionController::TransactionController(BookController& bc, StudentController& sc, AdminController& ac)
	: bookController(bc), studentController(sc), adminController(ac) {
}

const std::vector<Transaction>& TransactionController::index() const {
	return transactions;
}

bool TransactionController::borrowBook(const std::wstring& bookISBN, const std::wstring& studentID, const std::wstring& adminID, const std::wstring& borrowDate) {
	if (bookISBN.empty() || studentID.empty() || adminID.empty() || borrowDate.empty()) {
		return false;
	}

	//Verify the book ISBN exists in BookController
	bool bookExists = false;
	for (const auto& book : bookController.index()) {
		if (book.isbn == bookISBN) {
			bookExists = true;
			break;
		}
	}
	if (!bookExists) {
		return false;
	}

	//Verify the student ID exists in StudentController
	bool studentExists = false;
	for (const auto& student : studentController.index()) {
		if (student.studentID == studentID) {
			studentExists = true;
			break;
		}
	}
	if (!studentExists) {
		return false;
	}

	//Verify the admin ID exists in AdminController
	bool adminExists = false;
	for (const auto& admin : adminController.index()) {
		if (admin.adminID == adminID) {
			adminExists = true;
			break;
		}
	}
	if (!adminExists) {
		return false;
	}

	//Prevent borrowing if this book is currently borrowed and not yet returned
	for (const auto& trn : transactions) {
		if (trn.bookISBN == bookISBN && !trn.isReturned) {
			return false;
		}
	}

	//Generate consecutive ID
	std::wstringstream ss;
	ss << L"TRN_" << std::setw(3) << std::setfill(L'0') << nextTransactionID++;

	Transaction newTransaction;
	newTransaction.transactionID = ss.str();
	newTransaction.bookISBN = bookISBN;
	newTransaction.studentID = studentID;
	newTransaction.adminID = adminID;
	newTransaction.borrowDate = borrowDate;
	newTransaction.returnDate = L"";
	newTransaction.isReturned = false;

	transactions.push_back(newTransaction);
	return true;
}

bool TransactionController::returnBook(int index, const std::wstring& returnDate) {
	if (index < 0 || index >= static_cast<int>(transactions.size())) {
		return false;
	}
	if (transactions[index].isReturned || returnDate.empty()) {
		return false;
	}

	transactions[index].isReturned = true;
	transactions[index].returnDate = returnDate;
	return true;
}

bool TransactionController::destroy(int index) {
	if (index < 0 || index >= static_cast<int>(transactions.size())) {
		return false;
	}

	transactions.erase(transactions.begin() + index);
	return true;
}