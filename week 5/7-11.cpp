#include<iostream>
using namespace std;
class BaseClass
{
public:
	void fn1()
	{
		cout << "BaseClass fn1()" << endl;
	}
	void fn2()
	{
		cout << "BaseClass fn2()" << endl;
	}
};
class DerivedClass :public BaseClass
{
public:
	void fn1()
	{
		cout << "DerivedClass fn1()" << endl;
	}
	void fn2()
	{
		cout << "DerivedClass fn2()" << endl;
	}
};
int main()
{
	DerivedClass d1;
	cout << "派生对象调用" << endl;
	d1.fn1();
	d1.fn2();
	cout << "BaseClass指针调用" << endl;
	BaseClass* pb = &d1;
	pb->fn1();
	pb->fn2();
	cout << "DerivedClass指针调用" << endl;
	DerivedClass* pd = &d1;
	pd->fn1();
	pd->fn2();
	return 0;

}