#include<iostream>
using namespace std;
class SimpleCircle 
{
private:
	int* itsRadius;
public:
	SimpleCircle(int r = 0)
	{
		itsRadius = new int(r);
	}
	SimpleCircle(const SimpleCircle& other)
	{
		itsRadius = new int(*other.itsRadius);
	}
	~SimpleCircle()
	{
		delete itsRadius;
		itsRadius = nullptr;
	}
	void setRadius(int r)
	{
		*itsRadius = r;
	}
	int getRadius()
	{
		return *itsRadius;
	}
};
int main()
{
	SimpleCircle c1(10);
	cout << "c1的半径为" <<c1.getRadius() << endl;
	c1.setRadius(20);
	cout << "修改后c1的半径为" << c1.getRadius() << endl;
		SimpleCircle c2 = c1;
		cout << "c2的半径为" << c2.getRadius() << endl;
		return 0;
}