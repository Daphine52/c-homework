#include<iostream>
using namespace std;
class Shape 
{
public:
	virtual double getArea()=0;
	virtual double getPerim()=0;
	virtual ~Shape(){}
};
class Rectangle :public Shape
{
public:
	Rectangle(double width,double height):w(width),h(height){}
	double getArea()override
	{
		return w * h;
	}
	double getPerim()override
	{
		return 2 * (w + h);
	}
private:
	double w, h;
};
class Circle :public Shape
{
private:
	double r;
	const double p = 3.14;
public:
	Circle(double radius):r(radius){}
	double getArea()override
	{
		return p * r * r;
	}
	double getPerim()override
	{
		return 2 * p * r;
	}
};
int main()
{
	Shape* p;
	Rectangle r(5, 2);
	p = &r;
	cout << "矩形的面积为" << p->getArea() << endl;
	cout << "矩形的周长为" << p->getPerim() << endl;
	Circle c(5);
	p = &c;
	cout << "圆的面积为" << p->getArea() << endl;
	cout << "圆的周长为" << p->getPerim() << endl;
	return 0;
}