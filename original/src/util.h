#ifndef UTIL_H
#define UTIL_H
#include <string>

#define FPS 60



//! exception class
class Exiter
{
public:
	std::string message;
	int value;
	Exiter(std::string m);
	Exiter(std::string m, int val);
};

void clip(int &x, int l, int u);
int ndclip(int x, int l, int u);

#endif

