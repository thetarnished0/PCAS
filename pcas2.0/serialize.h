#pragma once
#include <miracl/miracl.h>
#include <miracl/big.h>
#include <miracl/ecn.h>
#include <sstream>
#include <string>


static vector<string> split(const string& s, char del) {
    vector<string> res;
    stringstream ss(s);
    string part;
    while (getline(ss, part, del)) if (!part.empty()) res.push_back(part);
    return res;
}

static string serialize_big(const Big& b) {
	stringstream ss;
	ss << b;
	string s = ss.str();
	ss.str("");
	return s;
}

static Big unserialize_big(const string& s) {
    //std::cout << "in un big" << endl;
    //std::cout << s << endl;
	stringstream ss;
	ss << s;
	size_t size = ss.tellp();
	char* lxx = new char[size + 1];
	ss.read(lxx, size);
	lxx[size] = '\0';
	//std::cout << lxx << endl;
	Big b = lxx;
	//std::cout << "hhhhelllllelllffffff" << endl;
	ss.str("");
	delete[] lxx;
	return b;
}

static string serialize_ecn(const ECn& e) {
	stringstream ss;
	ss << e;
	string s = ss.str();
	ss.str("");
	return s;
}

static ECn unserialize_ecn(const string& s) {
    //std::cout << "in un ecn" << endl;
	stringstream ss;
	ss << s;
	char temp;
	ss >> temp;//"("
	
	string x_s,y_s;
	getline(ss, x_s, ','); 
	getline(ss, y_s, ')');
	//std::cout << x_s<<endl;
	
	Big x,y;
	x = unserialize_big(x_s);
	//std::cout << "hhhhelllllelllffffff" << endl;
	y = unserialize_big(y_s);
	ECn e = ECn(x,y);
	ss.str("");
	return e;
}

