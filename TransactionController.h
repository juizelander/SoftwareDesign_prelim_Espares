#pragma once
#include <string>
#include <vector>
#include "TransactionRecord.h"
#include "BookController.h"
#include "StudentController.h"
#include "AdminController.h"

class TransactionController {
private:
	std::vector<Transaction> transactions;
	int nextTransactionID = 1; 

	BookController& bookController;
	StudentController& studentController;
	AdminController& adminController;

public:
	TransactionController(BookController& bc, StudentController& sc, AdminController& ac);

	const std::vector<Transaction>& index() const;


	bool borrowBook(const std::wstring& bookISBN, const std::wstring& studentID, const std::wstring& adminID, const std::wstring& borrowDate);

	
	bool returnBook(int index, const std::wstring& returnDate);

	bool destroy(int index);
};