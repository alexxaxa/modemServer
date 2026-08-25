/*
База реализована на том основании, что между элементами
[,*,. всегда есть буквенная прослойка.
В противном случае реализация значительно усложняется.
*/


#include <cstring>
#include "pattern.h"
// Основной класс, который реализует поиск по часттям слов
pattern::pattern()
{
	next = nullptr;
}

pattern::~pattern()
{
	if(next) {
		delete next;
	}
}


void pattern::createPattern(char * req, char * ans) {
	char *pos = strpbrk(req, ".*[");
	if (!pos) {
		request = req;
		answer = ans;
		return;
	}

	request = std::string(req, pos - req);
	req = pos;
	if(!strncmp(req, ".", 1)) {
		req += std::strlen(".");
		next = new patternPoint();
	} else if (!strncmp(req, "*", 1)) {
		req += std::strlen("*");
		next = new patternStar();
	} else if (!strncmp(req, "[", 1)) {
		req += std::strlen("[");
		char *posBracket = strpbrk(req, ",]");
		patternBracket * pBracket = new patternBracket();
		next = pBracket;
		while(posBracket) {
			if(!strncmp(req, "]", 1)) {
				req +=std::strlen("]");
				break;
			} else {
				*posBracket = 0;
				pBracket->listReq.push_back(req);		
				req = posBracket + std::strlen(",");
			}
			posBracket = strpbrk(req, ",]");
		}
	}
	
	if(!strlen(req)) {
		next->answer = ans;
		return;
	}
	next->next = new pattern();
	return(next->next->createPattern(req, ans));	
}

std::string pattern::patternCmp(char * req)
{
	std::string res="";
	if(strlen(req) < request.size()) {
		return res;
	}
	if(strncmp(req, request.c_str(), request.size())) {
		return res;
	}
	if(!next)
	{
		if(strlen(req) != request.size()) {
			return res;
		}
		return answer;
	}
	req += request.size();
	return(next->patternCmp(req));
}


// Подкласс, который реализует поиск по точке
patternPoint::patternPoint()
{
	request = ".";
}

std::string patternPoint::patternCmp(char * req)
{
	std::string res;
	if(strlen(req) < 1) {
		return res;
	}
	
	if(!next)
	{
		return answer;
	}
	req += request.size();
	return(next->patternCmp(req));
}

// Подкласс, который реализует поиск по точке
patternStar::patternStar()
{
	request = "*";
}	

std::string patternStar::patternCmp(char * req)
{
	std::string res;
	if(!next)
	{
		return answer;
	}
	
	
	std::string reqStr = req;
	size_t pos = reqStr.find(next->getRequest());
	if(pos == std::string::npos) {
		return res;
	}
	
	req += pos;
	return(next->patternCmp(req));
}

patternBracket::patternBracket()
{
	request = "";
}

// Подкласс, который реализует поиск по вавриации значений
std::string patternBracket::patternCmp(char * req)
{
	std::string res;
	if(strlen(req) < 1) {
		return res;
	}

	for(auto strReq : listReq)	{
		if(strlen(req) < strReq.size()) {
			continue;
		}
		if(!strncmp(req, strReq.c_str(), strReq.size())) {
			req += strReq.size();
			if(!next)
			{
				return answer;
			}
			return(next->patternCmp(req));
		}
	}
	return res;
}
