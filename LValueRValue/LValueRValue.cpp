/******************************************************************************

                              Online C++ Compiler.
               Code, Compile, Run and Debug C++ program online.
Write your code in this editor and press "Run" button to compile and execute it.

*******************************************************************************/
/*
Even though we passed 42 (an rvalue), inside wrapper, 
the parameter arg has a name. In C++, if it has a name, it is an lvalue.
Therefore, it calls the wrong overload.
The Solution: Reference Collapse & std::forwardTo preserve
the original "valueness" (lvalue remains lvalue, rvalue remains rvalue), 
C++ uses a feature called Reference Collapsing Rules combined with std::forward.
When a template takes T&& (called a Universal Reference or Forwarding Reference),
the compiler evaluates T like this:*/
#include <iostream>
void process(int& x) { std::cout << "Lvalue\n"; }
void process(int&& x) { std::cout << "Rvalue\n"; }

template <typename T>
void wrapper(T&& arg) {
    process(arg); // Inside the function, 'arg' HAS A NAME, so it acts as an lvalue!
    process(std::forward<T>(arg));
}

int main() {
    wrapper(42); // 42 is an rvalue, but wrapper calls process(int& x) -> Prints "Lvalue"
}