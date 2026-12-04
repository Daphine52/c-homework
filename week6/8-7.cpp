#include<iostream>
using namespace std;
class Point
{
private:
	int x, y;
public:
	Point(int a=0,int b=0):x(a),y(b){}
	Point& operator++()
	{
		x++;
		y++;
		return *this;
	}
	Point operator++(int)
	{
		Point temp = *this;
		x++;
		y++;
		return temp;
	}
	Point& operator--()
	{
		x--;
		y--;
		return *this;
	}
	Point operator--(int)
	{
		Point temp = *this;
		x--;
		y--;
		return temp;
	}
	void getPoint()
	{
		cout << "(" << x << "," << y << ")" << endl;
	}
};
int main()
{
	Point p(5, 2);
	cout << "初始点为";
	p.getPoint();
	cout << "前置++";
	++p;
	p.getPoint();
	cout << "后置++";
	p++;
	p.getPoint();
	cout << "前置--";
	--p;
	p.getPoint();
	cout << "后置--";
	p--;
	p.getPoint();
	return 0;
}