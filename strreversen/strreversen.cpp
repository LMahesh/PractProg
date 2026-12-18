
/*
* --reverese string with using inbuild only point n/2 iterations reqired
*/
#include <iostream>
#include <cstring>

char* reverstring(char* str)
{
    //int count = strlen(str);

    char* right = str + strlen(str) - 1;
    char* left = str;
    while (left < right)
    {
        char temp = *left;
        *left = *right;
        *right = temp;
        right--;
        left++;
        // count--;

    }
    return str;
}
int main()
{
    std::cout << "Hello World" << std::endl;


    // producer.join();
     //consumer.join();
    char str1[] = "hello";
    char* str = reverstring(str1);
    std::cout << str << std::endl;
    return 0;
}