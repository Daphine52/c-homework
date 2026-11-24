#include<string>
#include<iostream>
using namespace std;
void reverse(string& s)
{
	if (s.size() <= 1)
		return;
	char temp = s[0];
	s[0] = s[s.size() - 1];
	s[s.size() - 1] = temp;
	string mid = s.substr(1, s.size() - 2);
	reverse(mid);
	s = s[0] + mid + s.back();
}
int main()
{
	string str;
	cout << "请输入字符串";
	getline(cin, str);
	reverse(str);
	cout << "反转后" << str << endl;
	return 0;
}