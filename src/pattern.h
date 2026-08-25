#ifndef PATTERN_H
#define PATTERN_H

#include <string>
#include <list>
//class pattern;

class pattern {
public:
	pattern();
	~pattern();
	
virtual std::string patternCmp(char * req);
	void createPattern(char * req, char * ans);
	std::string getRequest(){return request;};
							 
protected:
	std::string answer;
	std::string request;
	pattern * next;					 
};
	
class patternPoint : public pattern {
public:
	patternPoint();
	std::string patternCmp(char * req) override;
//	void createPattern(char * req, char * ans);
};
	
class patternStar : public pattern {
public:
	patternStar();
	std::string patternCmp(char * req) override;
//	void createPattern(char * req, char * ans);
};

class patternBracket : public pattern {
public:
	patternBracket();
	std::string patternCmp(char * req) override;
	std::list<std::string> listReq;
//	void createPattern(char * req, char * ans);
};
	
#endif 	//PATTERN_H	