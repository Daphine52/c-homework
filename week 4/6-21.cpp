#include<iostream>
#include<string>
#include<cctype>
using namespace std;
int countnumber(const string& s)
{
	int num = 0;
	for (char ch : s)
	{
		if (isalpha(ch))
		{
			num++;
		}
	}
	return num;
}
int main()
{
	string str;
	cout << "请输入一个句子";
	getline(cin, str);
	int sum = countnumber(str);
	cout << "字母总数" << sum << endl;
	return 0;
}