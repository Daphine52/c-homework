#ifndef XYZ_H
#define XYZ_H
#include<iostream>
class X;
void h(X* p);
class Y
{
public:
	void g(X* p);
};
class X
{
private:
	int i;
public:
	X(int val=0):i(val){}
	friend void Y::g(X* p);
	friend class Z;
	friend void h(X* p);
	int geti()
	{ 
		return i;
	}
};
class Z
{
public:
	void f(X* p)
	{
		p->i += 5;
	}
};
inline void Y::g(X* p)
{
	p->i+= 1;
}
inline void h(X* p)
{
	p->i += 10;
}
#endif