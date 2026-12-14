#pragma once
#include <string>

struct Transaction {
	std::wstring transactionID;   
	std::wstring bookISBN;        
	std::wstring bookTitle;      
	std::wstring studentID;       
	std::wstring studentName;     
	std::wstring adminID;         
	std::wstring adminName;       
	std::wstring borrowDate;
	std::wstring returnDate;      
	bool isReturned = false;      
};