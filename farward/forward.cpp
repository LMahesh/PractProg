/******************************************************************************

                              Online C++ Compiler.
               Code, Compile, Run and Debug C++ program online.
Write your code in this editor and press "Run" button to compile and execute it.

*******************************************************************************/

#include <iostream>

using namespace std;

void func(int& y)
{

    std::cout << "L value test function" << std::endl;
}

void func(int&& y)
{

    std::cout << " R value test function" << std::endl;
}

template<typename T>
void Tfunction(T& x)
{
    func(std::forward<T>(x));
    func((x));

}

int main()
{
    std::cout << "Hello World" << std::endl;
    Tfunction<int>(5);

    return 0;
}