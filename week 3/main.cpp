#include<iostream>
#include "XYZ.h"
using namespace std;
int main()
{
	X obj(0);
	Y y;
	Z z;
	cout << "初始i=" << obj.geti() << endl;
	y.g(&obj);
	cout << "调用Y::g后i=" << obj.geti() << endl;
	z.f(&obj);
	cout << "调用Z::f后i=" << obj.geti() << endl;
	h(&obj);
	cout << "调用h后i=" << obj.geti() << endl;
	return 0;
}