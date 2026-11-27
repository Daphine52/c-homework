#include<iostream>
using namespace std;
class Shape
{
	virtual double getArea()
	{
		return 0;
	}
};
class Rectangle :public Shape
{
protected:
	double width;
	double height;
public:
	Rectangle(double w,double h):width(w),height(h){}
	double getArea()override
	{
		return width * height;
	}
};
class Circle:public Shape
{
protected:
	double r;
public:
	Circle(double radius):r(radius){}
	double getArea()override
	{
		return 3.14 * r * r;
	}
};
class Square :public Rectangle
{
public:
	Square(double side):Rectangle(side,side){}
};
int main()
{
	Rectangle r(3, 4);
	Circle c(2);
	Square s(5);
	cout << "矩形的面积为" << r.getArea() << endl;
	cout << "圆形的面积为" << c.getArea() << endl;
	cout << "正方形的面积为" << s.getArea() << endl;
	return 0;
}