#include<iostream>
using namespace std;
class Cat
{
private:
	static int numOfCats;
public:
	Cat()
	{
		numOfCats++;
	}
	static int getNumOfCats()
	{
		return numOfCats;
	}
};
int Cat::numOfCats = 0;
int main()
{
	cout << "猫的数量为" << Cat::getNumOfCats() << endl;
	Cat c1;
	Cat c2;
	Cat c3;
	cout << "猫的数量为" << Cat::getNumOfCats() << endl;
	return 0;
}